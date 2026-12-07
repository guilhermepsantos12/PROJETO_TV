#include <Arduino.h>

int pinSensor = 4;
int pinLed = 7;

void setup() {
  Serial.begin(9600);
  pinMode(pinSensor, INPUT);
  pinMode(pinLed, OUTPUT);
}

void loop() {
  int leituraSensor = digitalRead(pinSensor);
  
  if(leituraSensor == HIGH){
    Serial.println("ACIONADO!!!");

    digitalWrite(pinLed, HIGH);
  }
  else{
    digitalWrite(pinLed, LOW);
    Serial.println("NÃO ACIONOU !!!");
  }

  delay(300);
}

