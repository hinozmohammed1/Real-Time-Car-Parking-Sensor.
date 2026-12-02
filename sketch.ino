
struct TaskInfo {
  const char *name;
  uint32_t C;
  uint32_t T;
  UBaseType_t prio;
  volatile uint32_t runs, worst, misses;
};

TaskInfo tasks[] = {
  { "distance", 5, 12, 4, 0, 0, 0 },
  { "brakes",   2, 15, 3, 0, 0, 0 },
  { "buzzer",   5, 20, 2, 0, 0, 0 },
  { "display",  2, 30, 1, 0, 0, 0 },
};

const int N = sizeof(tasks) / sizeof(tasks[0]);

SemaphoreHandle_t screenLock;
uint32_t loopsPerMs = 0;

void busyWork(uint32_t ms) {
  for (volatile uint32_t i = 0; i < ms * loopsPerMs; i++) { }
}

void periodic(void *param) {
  TaskInfo *t = (TaskInfo *)param;
  TickType_t release = xTaskGetTickCount();

  for (;;) {
    vTaskDelayUntil(&release, pdMS_TO_TICKS(t->T));

    digitalWrite(18, HIGH);
    digitalWrite(19, HIGH);

    busyWork(t->C);

    digitalWrite(18, LOW);
    digitalWrite(19, LOW);

    uint32_t resp =
      (xTaskGetTickCount() - release) * portTICK_PERIOD_MS;

    t->runs++;

    if (resp > t->worst) t->worst = resp;
    if (resp > t->T) t->misses++;
  }
}

void reporter(void *param) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(2000));

    xSemaphoreTake(screenLock, portMAX_DELAY);

    Serial.printf("---- t = %lu ms ----\n", millis());

    for (int i = 0; i < N; i++) {
      Serial.printf(
        "%-10s C=%2lu T=%3lu prio=%u runs=%4lu worst=%3lu ms misses=%lu\n",
        tasks[i].name,
        tasks[i].C,
        tasks[i].T,
        (unsigned)tasks[i].prio,
        tasks[i].runs,
        tasks[i].worst,
        tasks[i].misses
      );
    }

    xSemaphoreGive(screenLock);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(18, OUTPUT);
  pinMode(19, OUTPUT);

  digitalWrite(18, LOW);
  digitalWrite(19, LOW);

  screenLock = xSemaphoreCreateMutex();

  uint32_t start = millis();
  uint32_t count = 0;

  while (millis() - start < 100) {
    for (volatile uint32_t i = 0; i < 1000; i++) { }
    count += 1000;
  }

  loopsPerMs = count / 100;

  if (loopsPerMs == 0) loopsPerMs = 1;

  Serial.printf("calibration: %lu loops per ms\n", loopsPerMs);

  for (int i = 0; i < N; i++) {
    xTaskCreatePinnedToCore(
      periodic,
      tasks[i].name,
      4096,
      &tasks[i],
      tasks[i].prio,
      NULL,
      1
    );
  }

  xTaskCreatePinnedToCore(
    reporter,
    "report",
    4096,
    NULL,
    0,
    NULL,
    1
  );
}

void loop() {
  vTaskDelay(portMAX_DELAY);
}
