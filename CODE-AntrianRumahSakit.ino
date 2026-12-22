#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
const uint8_t PIN_BTN_REG   = 5;  
const uint8_t PIN_BTN_EMERG = 3;  
const uint8_t PIN_BTN_CALL  = 4;  
const uint8_t PIN_BUZZER    = 8;  
const uint8_t PIN_LED_RED   = 9;  
const uint8_t PIN_LED_GREEN = 10; 
struct PasienNode {
  int nomorAntrean;
  bool isDarurat;
  PasienNode* prev;
  PasienNode* next;
};

PasienNode* head = nullptr;
PasienNode* tail = nullptr;

int counterNomor = 1;
int totalAntrean = 0;
bool lastRegState   = HIGH;
bool lastEmergState = HIGH;
bool lastCallState  = HIGH;


void bunyiNormal() {
  tone(PIN_BUZZER, 800, 150);
  delay(180);
  noTone(PIN_BUZZER);
}

void bunyiDarurat() {
  tone(PIN_BUZZER, 1500, 120);
  delay(150);
  tone(PIN_BUZZER, 1000, 120);
  delay(150);
  tone(PIN_BUZZER, 1500, 180);
  delay(200);
  noTone(PIN_BUZZER);
}

void bunyiPanggil() {
  tone(PIN_BUZZER, 1000, 150);
  delay(180);
  tone(PIN_BUZZER, 1400, 280);
  delay(300);
  noTone(PIN_BUZZER);
}

void bunyiKosong() {
  tone(PIN_BUZZER, 300, 300);
  delay(320);
  noTone(PIN_BUZZER);
}

void bunyiBatal() {
  tone(PIN_BUZZER, 500, 140);
  delay(170);
  tone(PIN_BUZZER, 350, 250);
  delay(270);
  noTone(PIN_BUZZER);
}

void updateIndikatorIdle() {
  lcd.clear();
  if (head == nullptr) {
    digitalWrite(PIN_LED_RED, LOW);
    digitalWrite(PIN_LED_GREEN, LOW);
    lcd.setCursor(0, 0);
    lcd.print(F("KLINIK SIAP"));
    lcd.setCursor(0, 1);
    lcd.print(F("Antrean: 0"));
  } else {
    if (head->isDarurat) {
      digitalWrite(PIN_LED_RED, HIGH);
      digitalWrite(PIN_LED_GREEN, LOW);
    } else {
      digitalWrite(PIN_LED_RED, LOW);
      digitalWrite(PIN_LED_GREEN, HIGH);
    }
    lcd.setCursor(0, 0);
    lcd.print(F("Next: #"));
    lcd.print(head->nomorAntrean);
    if (head->isDarurat) lcd.print(F(" [IGD]"));

    lcd.setCursor(0, 1);
    lcd.print(F("Total Antre: "));
    lcd.print(totalAntrean);
  }
}

void tambahPasien(bool isDarurat) {
  PasienNode* baru = new PasienNode;
  if (baru == nullptr) {
    Serial.println(F("[ERROR] Memori penuh!"));
    return;
  }

  baru->nomorAntrean = counterNomor++;
  baru->isDarurat = isDarurat;
  baru->prev = nullptr;
  baru->next = nullptr;

  if (head == nullptr) {
    head = tail = baru;
  } else if (isDarurat) {
    if (!head->isDarurat) {
      baru->next = head;
      head->prev = baru;
      head = baru;
    } else {
      PasienNode* curr = head;
      while (curr->next != nullptr && curr->next->isDarurat) {
        curr = curr->next;
      }
      baru->next = curr->next;
      baru->prev = curr;
      if (curr->next != nullptr) {
        curr->next->prev = baru;
      } else {
        tail = baru;
      }
      curr->next = baru;
    }
  } else {
    tail->next = baru;
    baru->prev = tail;
    tail = baru;
  }

  totalAntrean++;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Daftar: #"));
  lcd.print(baru->nomorAntrean);
  if (isDarurat) lcd.print(F(" [IGD]"));
  lcd.setCursor(0, 1);
  lcd.print(F("Total Antre: "));
  lcd.print(totalAntrean);

  if (isDarurat) {
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_GREEN, LOW);
    Serial.print(F("[DARURAT] Pasien #"));
    Serial.print(baru->nomorAntrean);
    Serial.println(F(" diprioritaskan!"));
    bunyiDarurat();
  } else {
    digitalWrite(PIN_LED_GREEN, HIGH);
    Serial.print(F("[NORMAL] Pasien #"));
    Serial.print(baru->nomorAntrean);
    Serial.println(F(" masuk antrean."));
    bunyiNormal();
  }

  delay(700);
  updateIndikatorIdle();
}

void panggilPasien() {
  if (head == nullptr) {
    Serial.println(F("[INFO] Antrean kosong."));
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("Antrean Kosong"));
    lcd.setCursor(0, 1);
    lcd.print(F("Silakan Daftar"));
    bunyiKosong();
    delay(600);
    updateIndikatorIdle();
    return;
  }

  PasienNode* dipanggil = head;
  int no = dipanggil->nomorAntrean;
  bool darurat = dipanggil->isDarurat;

  head = head->next;
  if (head != nullptr) {
    head->prev = nullptr;
  } else {
    tail = nullptr;
  }

  delete dipanggil;
  totalAntrean--;

  Serial.print(F("[PANGGIL] Pasien #"));
  Serial.print(no);
  Serial.println(darurat ? F(" (PRIORITAS)") : F(" (REGULER)"));

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("PANGGIL: #"));
  lcd.print(no);
  if (darurat) lcd.print(F("!"));
  lcd.setCursor(0, 1);
  lcd.print(F("Sisa Antre: "));
  lcd.print(totalAntrean);

  bunyiPanggil();
  delay(900);
  updateIndikatorIdle();
}

void batalkanPasien(int targetNomor) {
  if (head == nullptr) {
    Serial.println(F("[BATAL] Antrean kosong."));
    bunyiKosong();
    return;
  }

  PasienNode* curr = head;
  while (curr != nullptr && curr->nomorAntrean != targetNomor) {
    curr = curr->next;
  }

  if (curr == nullptr) {
    Serial.print(F("[BATAL] Pasien #"));
    Serial.print(targetNomor);
    Serial.println(F(" tidak ditemukan."));
    bunyiKosong();
    return;
  }

  if (curr == head && curr == tail) {
    head = tail = nullptr;
  } else if (curr == head) {
    head = head->next;
    head->prev = nullptr;
  } else if (curr == tail) {
    tail = tail->prev;
    tail->next = nullptr;
  } else {
    curr->prev->next = curr->next;
    curr->next->prev = curr->prev;
  }

  delete curr;
  totalAntrean--;

  Serial.print(F("[BATAL] Pasien #"));
  Serial.print(targetNomor);
  Serial.println(F(" dihapus dinamis."));

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Batal: #"));
  lcd.print(targetNomor);
  lcd.setCursor(0, 1);
  lcd.print(F("Sisa Antre: "));
  lcd.print(totalAntrean);

  bunyiBatal();
  delay(800);
  updateIndikatorIdle();
}

void cetakDaftarAntrean() {
  Serial.println(F("\n=== ANTREAN (HEAD -> TAIL) ==="));
  if (head == nullptr) {
    Serial.println(F("(Kosong)"));
  } else {
    PasienNode* curr = head;
    int posisi = 1;
    while (curr != nullptr) {
      Serial.print(posisi++);
      Serial.print(F(". Pasien #"));
      Serial.print(curr->nomorAntrean);
      Serial.println(curr->isDarurat ? F(" [DARURAT]") : F(" [Normal]"));
      curr = curr->next;
    }
  }
  Serial.println(F("==============================\n"));
}

void setup() {
  Serial.begin(9600);

  pinMode(PIN_BTN_REG, INPUT_PULLUP);
  pinMode(PIN_BTN_EMERG, INPUT_PULLUP);
  pinMode(PIN_BTN_CALL, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  noTone(PIN_BUZZER);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(F("Sistem Antrean"));
  lcd.setCursor(0, 1);
  lcd.print(F("DoublyLinkedList"));
  delay(1000);
  updateIndikatorIdle();
  while (Serial.available() > 0) Serial.read();
  lastRegState   = digitalRead(PIN_BTN_REG);
  lastEmergState = digitalRead(PIN_BTN_EMERG);
  lastCallState  = digitalRead(PIN_BTN_CALL);

  Serial.println(F("=== SISTEM ANTREAN KLINIK ==="));
  Serial.println(F("Perintah: D=Normal, P=Darurat, N=Panggil, B <no>=Batal, L=Lihat"));
}

void loop() {
  bool curReg = digitalRead(PIN_BTN_REG);
  if (lastRegState == HIGH && curReg == LOW) {
    delay(50);
    if (digitalRead(PIN_BTN_REG) == LOW) {
      tambahPasien(false);
    }
  }
  lastRegState = curReg;

  bool curEmerg = digitalRead(PIN_BTN_EMERG);
  if (lastEmergState == HIGH && curEmerg == LOW) {
    delay(50);
    if (digitalRead(PIN_BTN_EMERG) == LOW) {
      tambahPasien(true);
    }
  }
  lastEmergState = curEmerg;

  bool curCall = digitalRead(PIN_BTN_CALL);
  if (lastCallState == HIGH && curCall == LOW) {
    delay(50);
    if (digitalRead(PIN_BTN_CALL) == LOW) {
      panggilPasien();
    }
  }
  lastCallState = curCall;

  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'D' || cmd == 'd') {
      tambahPasien(false);
    } else if (cmd == 'P' || cmd == 'p') {
      tambahPasien(true);
    } else if (cmd == 'N' || cmd == 'n') {
      panggilPasien();
    } else if (cmd == 'L' || cmd == 'l') {
      cetakDaftarAntrean();
    } else if (cmd == 'B' || cmd == 'b') {
      int noBatal = Serial.parseInt();
      if (noBatal > 0) batalkanPasien(noBatal);
    }
  }
}