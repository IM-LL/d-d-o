#include <DHT.h>

#define DHTPIN 7
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

int soilPin = A0;
int phPin = A1;

void setup() {
  Serial.begin(9600);
  dht.begin();
  delay(3000);
}

void loop() {
  int soilValue = analogRead(soilPin);

  long total = 0;

  for (int i = 0; i < 50; i++) {
    total += analogRead(phPin);
    delay(20);
  }

  float phRaw = total / 50.0;
  float voltage = phRaw * 5.0 / 1023.0;
  float ph = 7.0 + (phRaw - 385.0) * 2.0 / 55.0;

  Serial.print("{\"soil_raw\":");
  Serial.print(soilValue);

  Serial.print(",\"ph_raw\":");
  Serial.print(phRaw, 2);

  Serial.print(",\"ph_voltage\":");
  Serial.print(voltage, 3);

  Serial.print(",\"ph_estimated\":");
  Serial.print(ph, 2);

  Serial.print(",\"temperature_c\":null");
  Serial.print(",\"humidity_percent\":null");

  Serial.println("}");

  delay(4000);
}
