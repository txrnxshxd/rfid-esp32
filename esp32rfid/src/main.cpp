#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>

#define RST_PIN 17
#define SS_PIN 5

char ssid[] = "DIR-615-7315";
char pass[] = "HomeNet@";

String content;

MFRC522 rfid(SS_PIN, RST_PIN);

LiquidCrystal_I2C lcd(0x27, 20, 4);

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);
  Wire.begin(21, 22);

  WiFi.begin(ssid, pass);
  Serial.print("Connecting to wifi");
  pinMode(2, OUTPUT);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    digitalWrite(2, HIGH);
    delay(500);
    digitalWrite(2, LOW);
  }

  Serial.println("WiFi connected, IP: ");
  Serial.print(WiFi.localIP());

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Prilozhite kartu");
  
  SPI.begin();
  rfid.PCD_Init();
  rfid.PCD_DumpVersionToSerial();
}

void printOnDisplay(uint8_t cursor, String message) {
  lcd.setCursor(0, cursor);
  lcd.print(message);
}

void readCard() {

  MFRC522::MIFARE_Key key;

    for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

    if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
      return;
    }

    byte block;
    byte len;
    MFRC522::StatusCode status;

//  Номер карты

    String content = "";

    for (byte i = 0; i < rfid.uid.size; i++) {
      content.concat(String(rfid.uid.uidByte[i] < 0x10 ? " 0" : " "));
      content.concat(String(rfid.uid.uidByte[i], HEX));
    }

    Serial.print(F("Номер карты:\t"));
    content.toUpperCase();
    Serial.println(content);

//  фамилия
    String lname = "";
    byte buffer1[18];
    block = 1;
    len = 18;
    status = rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));
    if (status != MFRC522::STATUS_OK) {
      Serial.print("Проверка ошибка: ");
      Serial.println(rfid.GetStatusCodeName(status));
      return;
    }

    status = rfid.MIFARE_Read(block, buffer1, &len);
    if (status != MFRC522::STATUS_OK) {
      Serial.print("Ошибка при считывании: ");
      Serial.println(rfid.GetStatusCodeName(status));
      return;
    }

    lcd.setCursor(0, 0);
    lcd.print("Hello!");

    lcd.setCursor(0, 1);
    Serial.print("Фамилия: ");
    for (uint8_t i = 0; i < 16; i++) {
      if (buffer1[i] != 32) {
        lname.concat((char)buffer1[i]);
        Serial.write(buffer1[i]);
      }
    }

    lcd.print(lname);

    // имя

    String fname = "";
    byte buffer2[18];
    block = 2;
    len = 18;
    status = rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));
    if (status != MFRC522::STATUS_OK) {
      Serial.print("Ошибка при проверке: ");
      Serial.println(rfid.GetStatusCodeName(status));
      return;
    }
    status = rfid.MIFARE_Read(block, buffer2, &len);
    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка при считывании: "));
      Serial.println(rfid.GetStatusCodeName(status));
      return;
    }

    lcd.setCursor(0, 2);
    Serial.print("Имя: ");
    for (uint8_t i = 0; i < 16; i++) {
      if (buffer2[i] != 32) {
        fname.concat((char)buffer2[i]);
        Serial.write(buffer2[i]);
      }
    }

    lcd.print(fname);

    // отчество

    String mname = "";
    byte buffer3[18];
    block = 5;
    len = 18;
    status = rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));
    if (status != MFRC522::STATUS_OK) {
      Serial.print("Ошибка при проверке: ");
      Serial.println(rfid.GetStatusCodeName(status));
      return;
    }
    status = rfid.MIFARE_Read(block, buffer3, &len);
    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка при считывании: "));
      Serial.println(rfid.GetStatusCodeName(status));
      return;
    }

    lcd.setCursor(0, 3);
    Serial.print("Отчество: ");
    for (uint8_t i = 0; i < 16; i++) {
      if (buffer3[i] != 32) {
        mname.concat((char)buffer3[i]);
        Serial.write(buffer3[i]);
      }
    }

    lcd.print(mname);
    Serial.println();

    delay(5000);
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();

}

void writeCard() {
  MFRC522::MIFARE_Key key;
    for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

    if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
      return;
    }

    Serial.print(F("НОМЕР КАРТЫ: "));
    for (byte i = 0; i < rfid.uid.size; i++) {
      Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
      Serial.print(rfid.uid.uidByte[i], HEX);
    }

    Serial.println();

    byte buffer[34];
    byte block;
    MFRC522::StatusCode status;
    byte len;

    Serial.setTimeout(20000L);

    Serial.println("ВВЕДИТЕ ФАМИЛИЮ. В конце поставьте #");
    len = Serial.readBytesUntil('#', (char *) buffer, 30);
    for (byte i = len; i < 30; i++) buffer[i] = ' ';

    block = 1;
    status = rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));

    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка проверки: "));
      Serial.print(rfid.GetStatusCodeName(status));
      return;
    }

    status = rfid.MIFARE_Write(block, buffer, 16);
    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка записи: "));
      Serial.print(rfid.GetStatusCodeName(status));
      return;
    }
    else Serial.println("ФАМИЛИЯ ЗАПИСАНА");
    Serial.println();

    Serial.println(F("ВВЕДИТЕ ИМЯ. В конце поставьте #"));
    len = Serial.readBytesUntil('#', (char *) buffer, 30);
    for (byte i = len; i < 30; i++) buffer[i] = ' ';

    block = 2;
    status = rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));

    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка проверки: "));
      Serial.print(rfid.GetStatusCodeName(status));
      return;
    }
    
    status = rfid.MIFARE_Write(block, buffer, 16);
    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка записи: "));
      Serial.print(rfid.GetStatusCodeName(status));
      return;
    } else Serial.println("ИМЯ ЗАПИСАНО");

    Serial.println(F("ВВЕДИТЕ ОТЧЕСТВО. В конце поставьте #"));
    len = Serial.readBytesUntil('#', (char *) buffer, 30);
    for (byte i = len; i < 30; i++) buffer[i] = ' ';

    block = 5;
    status = rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));

    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка проверки: "));
      Serial.print(rfid.GetStatusCodeName(status));
      return;
    }
    
    status = rfid.MIFARE_Write(block, buffer, 16);
    if (status != MFRC522::STATUS_OK) {
      Serial.print(F("Ошибка записи: "));
      Serial.print(rfid.GetStatusCodeName(status));
      return;
    } else Serial.println("ОТЧЕСТВО ЗАПИСАНО");
    Serial.println();
    Serial.println("***************************************************");
    Serial.println(" ");
    Serial.println(F("*** уберите карту *** "));
    Serial.println(" ");
    Serial.println("***************************************************");

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}

void loop() {
  bool method = false;

  if (method) {
    writeCard();
  }
  if (!method) {
    lcd.clear();
    readCard();
  }

}
