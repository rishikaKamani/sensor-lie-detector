// Sensor Lie Detector: decides whether a sensor reading can be trusted.
#include <esp_task_wdt.h>
#include <esp_system.h>

const int SENSOR = 34, GREEN = 25, YELLOW = 26, RED = 27, BUTTON = 14;
const int N = 20;                 // window: 20 samples = 2 seconds
const int SAMPLE_MS = 100;
const int WDT_SECONDS = 3;
const int SPIKE_JUMP = 1000;      // biggest believable change in 100 ms
const int NOISY_STEP = 150;       // a change this large counts as a "wobble"
const int NOISY_COUNT = 8;        // wobbles in one window that mean noise
const int SAFE_VALUE = 2048;

enum Mode { M_NORMAL, M_STUCK, M_SPIKE, M_NOISE, M_RAIL };
enum State { HEALTHY, SUSPECT, FAILED };
const char* modeName[]  = { "normal", "stuck", "spike", "noise", "rail" };
const char* stateName[] = { "HEALTHY", "SUSPECT", "FAILED" };

int mode = M_NORMAL, state = HEALTHY;
int buf[N], head = 0, count = 0;
int prevValue, lastGood, score = 0, tick = 0;
unsigned long lastSample = 0, lastPress = 0;
bool lastButton = HIGH;

// Reset the board if loop() stops running for WDT_SECONDS
void startWatchdog() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms = WDT_SECONDS * 1000;
  cfg.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) esp_task_wdt_init(&cfg);
#else
  esp_task_wdt_init(WDT_SECONDS, true);
#endif
  esp_task_wdt_add(NULL);         // watch the loop task
}

int readSensor() {
  int raw = analogRead(SENSOR);
  tick++;
  int v = raw;
  if (mode == M_NORMAL || mode == M_SPIKE) v = raw + random(-3, 4);  // natural jitter
  if (mode == M_STUCK)  v = prevValue;
  if (mode == M_SPIKE && tick % 30 == 0) v = raw > 2048 ? raw - 1500 : raw + 1500;  // one glitch every 3 s
  if (mode == M_NOISE)  v = raw + random(-600, 601);
  if (mode == M_RAIL)   v = 4095;
  return constrain(v, 0, 4095);
}

const char* detectFault(int v) {
  if (v <= 5 || v >= 4090) return "rail";
  if (abs(v - prevValue) > SPIKE_JUMP) return "spike";
  if (count < N) return "";

  int lo = 4095, hi = 0, wobbles = 0;
  for (int i = 0; i < N; i++) {
    lo = min(lo, buf[i]);
    hi = max(hi, buf[i]);
    if (i > 0 && abs(buf[(head + i) % N] - buf[(head + i - 1) % N]) > NOISY_STEP) wobbles++;
  }
  if (hi == lo) return "stuck";
  if (wobbles >= NOISY_COUNT) return "noisy";
  return "";
}

void checkButton() {
  bool b = digitalRead(BUTTON);
  if (b != lastButton && millis() - lastPress > 50) {   // debounce
    lastPress = millis();
    lastButton = b;
    if (b == LOW) mode = (mode + 1) % 5;
  }
}

// Type h in the serial monitor to freeze the code and test the watchdog
void checkSerial() {
  if (Serial.read() == 'h') {
    Serial.println("Hanging on purpose. Watchdog should reset the board...");
    Serial.flush();
    while (true) { }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN, OUTPUT);
  pinMode(YELLOW, OUTPUT);
  pinMode(RED, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);

  esp_reset_reason_t why = esp_reset_reason();
  if (why == ESP_RST_TASK_WDT || why == ESP_RST_WDT || why == ESP_RST_PANIC)
    Serial.println("Recovered from a watchdog or crash reset");
  else
    Serial.println("Normal start");

  prevValue = lastGood = analogRead(SENSOR);
  startWatchdog();
}

void loop() {
  esp_task_wdt_reset();           // "I am still alive"
  checkButton();
  checkSerial();
  if (millis() - lastSample < SAMPLE_MS) return;
  lastSample = millis();

  int v = readSensor();
  buf[head] = v;
  head = (head + 1) % N;
  if (count < N) count++;

  const char* fault = detectFault(v);
  bool bad = fault[0] != '\0';

  score = bad ? min(score + 2, 20) : max(score - 1, 0);
  if (score >= 10) state = FAILED;
  else if (score == 0) state = HEALTHY;
  else if (state != FAILED) state = SUSPECT;

  if (!bad && state == HEALTHY) lastGood = v;
  int output = state == FAILED ? SAFE_VALUE : lastGood;
  prevValue = v;

  digitalWrite(GREEN, state == HEALTHY);
  digitalWrite(YELLOW, state == SUSPECT);
  digitalWrite(RED, state == FAILED);

  Serial.printf("mode=%s raw=%d fault=%s score=%d state=%s output=%d\n",
                modeName[mode], v, bad ? fault : "none", score, stateName[state], output);
}
