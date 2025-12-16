/**
   Arduino Electronic Safe

   Copyright (C) 2020, Uri Shaked.
   Released under the MIT License.
*/

#include <LiquidCrystal.h>
#include <Keypad.h>
#include <Servo.h>
#include "SafeState.h"
#include "icons.h"

/* Locking mechanism definitions */
#define SERVO_PIN 6
#define SERVO_LOCK_POS 20
#define SERVO_UNLOCK_POS 90
Servo lockServo;

// Asignación del pin de Potenciometro
#define POT_PIN A4
// Asignación del rango de tolerancia
#define POT_TOLERANCE 50

// Estructura de usuario
struct User {
  String cedula;
  int dialPosition;
};

// Array de usuarios
User users[] = {
  {"30686958", 200},
  {"27451057", 800}
};
const int userCount = 2;

/* Display */
LiquidCrystal lcd(12, 11, 10, 9, 8, 7);

/* Keypad setup */
const byte KEYPAD_ROWS = 4;
const byte KEYPAD_COLS = 4;
byte rowPins[KEYPAD_ROWS] = {5, 4, 3, 2};
byte colPins[KEYPAD_COLS] = {A3, A2, A1, A0};
char keys[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, KEYPAD_ROWS, KEYPAD_COLS);

/* SafeState stores the secret code in EEPROM */
SafeState safeState;

void lock()
{
  lockServo.write(SERVO_LOCK_POS);
  safeState.lock();
}

void unlock()
{
  lockServo.write(SERVO_UNLOCK_POS);
}

// Mostrar mensaje de inicio
void showStartupMessage()
{
  lcd.setCursor(4, 0);
  lcd.print("Welcome!");
  delay(1000);

  lcd.setCursor(0, 2);
  String message = "ArduinoSafe v1.0";
  for (byte i = 0; i < message.length(); i++)
  {
    lcd.print(message[i]);
    delay(100);
  }
  delay(500);
}

// Ingresar código secreto
String inputSecretCode()
{
  lcd.setCursor(3, 1);
  // Mostrar mensaje de ingreso de código (8 espacios por la cédula)
  lcd.print("[________]");
  lcd.setCursor(4, 1);
  String result = "";
  while (result.length() < 8)
  {
    char key = keypad.getKey();
    if (key >= '0' && key <= '9')
    {
      lcd.print('*');
      result += key;
    }
  }
  return result;
}

// Mostrar mensaje de espera
void showWaitScreen(int delayMillis)
{
  lcd.setCursor(2, 1);
  lcd.print("[..........]");
  lcd.setCursor(3, 1);
  for (byte i = 0; i < 10; i++)
  {
    delay(delayMillis);
    lcd.print("=");
  }
}

// Mostrar mensaje de desbloqueo
void showUnlockMessage()
{
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.write(ICON_UNLOCKED_CHAR);
  lcd.setCursor(4, 0);
  lcd.print("Unlocked!");
  lcd.setCursor(15, 0);
  lcd.write(ICON_UNLOCKED_CHAR);
  delay(1000);
}

void safeUnlockedLogic()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.write(ICON_UNLOCKED_CHAR);
  lcd.setCursor(2, 0);
  lcd.print(" # to lock");
  lcd.setCursor(15, 0);
  lcd.write(ICON_UNLOCKED_CHAR);

  auto key = keypad.getKey();
  // Esperar a que se presione el botón #
  while (key != '#')
  {
    key = keypad.getKey();
  }

  // Mostrar mensaje de desbloqueo
  lcd.clear();
  lcd.setCursor(5, 0);
  lcd.write(ICON_UNLOCKED_CHAR);
  lcd.print(" ");
  lcd.write(ICON_RIGHT_ARROW);
  lcd.print(" ");
  lcd.write(ICON_LOCKED_CHAR);

  safeState.lock();
  lock();
  showWaitScreen(100);
}

// Logica de bloqueo
void safeLockedLogic()
{
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.write(ICON_LOCKED_CHAR);
  lcd.print(" Safe Locked! ");
  lcd.write(ICON_LOCKED_CHAR);

  String userCode = inputSecretCode();
  // Leer el valor del potenciometro
  int potValue = analogRead(POT_PIN);
  Serial.println(potValue);
  bool authorized = false;

  // Verificar si los valores proporcionados se encuentran en los usuarios registrados
  for (int i = 0; i < userCount; i++) {
    if (users[i].cedula == userCode) {
      if (potValue >= (users[i].dialPosition - POT_TOLERANCE) && 
          potValue <= (users[i].dialPosition + POT_TOLERANCE)) {
        authorized = true;  
        break;
      }
    }
  }

  showWaitScreen(200);

  // Si el usuario esta autorizado, desbloquear el safe
  if (authorized)
  {
    safeState.forceUnlock();
    showUnlockMessage();
    unlock();
  }
  // Si el usuario no esta autorizado, mostrar mensaje de denegacion
  else
  {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Access Denied!");
    showWaitScreen(1000);
  }
}

void setup()
{
  lcd.begin(16, 2);
  init_icons(lcd);

  lockServo.attach(SERVO_PIN);

  /* Make sure the physical lock is sync with the EEPROM state */
  Serial.begin(115200);
  if (safeState.locked())
  {
    lock();
  }
  else
  {
    unlock();
  }

  showStartupMessage();
}

void loop()
{
  // Si el safe esta bloqueado, mostrar mensaje de bloqueo
  if (safeState.locked())
  {
    safeLockedLogic();
  }
  // Si el safe esta desbloqueado, mostrar mensaje de desbloqueo
  else
  {
    safeUnlockedLogic();
  }
}
