#include <LiquidCrystal.h>

// RS, E, D4, D5, D6, D7
LiquidCrystal lcd(40, 41, 42, 43, 44, 45);

void setup() {
  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("GIZMO SEQUENCER");

  lcd.setCursor(0, 1);
  lcd.print("MVP3 - READY!");
}

void loop() {

}
