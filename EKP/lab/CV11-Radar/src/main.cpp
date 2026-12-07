//ver. 251201
#include <Arduino.h>
#include <Wire.h>              // umoznuje komunikaci pres I2C (https://cs.wikipedia.org/wiki/I%C2%B2C)
#include <Adafruit_GFX.h>      // knihovna pro gafiku (https://learn.adafruit.com/adafruit-gfx-graphics-library)
#include <Adafruit_SSD1306.h>  // knihovna pouziteho displeje SSD1306 (https://learn.adafruit.com/monochrome-oled-breakouts/wiring-128x64-oleds)
#include <arduinoFFT.h>        // knihovna pro vypocet rychle Fourierovy transformace, autor Enrique Condes (https://github.com/kosme/arduinoFFT)
#include <ESP32Encoder.h>      // knihovna pro vyhodnoceni otaceni rot. enkoderem vyuzivajici HW citac pulsu, autor Kevin Harrington (https://github.com/madhephaestus/ESP32Encoder/)

const byte screenWidth = 128;  // sirka displeje
const byte screenHeight = 64;  // vyska displeje
const byte pinLED = 2;         // cislo pinu, na ktery je na desce ESP32 pripojena modra LED dioda

const byte pinSW = 15;                      // cislo pinu, kam je pripojen spinac SW na rotacnim enkoderu
bool lastSwitchValInLoop;                   // kvuli lepsimu debouncingu obsahuje hodnotu pinu spinace v prubehu behu smycky loop()
volatile unsigned long lastTimeSwitch = 0;  // posledni cas, kdy doslo k zaznamenani prepnuti spinace
// hodnota prepinana prepinacem, volba zobrazenych dat
volatile int showOption = 0;  // (0->casovy prubeh zazneje, 1->jednostranne spektrum zazneje)

const byte pinCLK = 17;                                                    // TX2, pin pro pripojeni CLK rotacniho enkoderu
const byte pinDT = 16;                                                     // RX2, pin pro pripojeni DT rotacniho enkoderu
ESP32Encoder rotEncoder;                                                   // vytvoreni objektu enkoderu
int actEncoderValue = 0;                                                   // aktualni hodnota enkoderu
int indSamplingFreq = 3;                                                   // index vzorkovaci frekvence, kterou bude prepinat rotacni enkoder
const int allSamplingFreq[] = { 100, 200, 500, 1000, 2000, 5000, 10000 };  // vektor vzorkovacich frekvenci, mezi kterymi bude prepinat rotacni enkoder
int samplingFreq = allSamplingFreq[indSamplingFreq];                       // aktualni hodnota vzorkovaci frekvence
int samplingPer = 1e6 / samplingFreq;                                      // vzorkovaci perioda v us

// vytvoreni objektu tridy Adafruit_SSD1306, ktery ovlada pripojeny displej
// pripojte SCK na D22 a SDA na D21 (vychozi I2C komunikace ESP32)
Adafruit_SSD1306 display(screenWidth, screenHeight, &Wire, -1);  // -1 ->sdileny ESP32 reset pin

const byte ADCPin = 32;         // pin vstupu ADC
const uint16_t nSamples = 128;  // pocet vzorku signalu, ze kterych se bude pocitat spektrum
double samplesRe[nSamples];     // realna cast vzorku
double samplesIm[nSamples];     // imaginarni cast vzorku (nulova v nasem pripade)
double spectrum[nSamples];      // vektor se spocitanym spektrem
int spectrumShow[nSamples];     // vektor se spocitanym spektrem s hodnotami v rozsahu 0 az 63 predstavujici Y pozici pixelu

unsigned long startSamplTime;  // okamzik, kdy zacalo vzorkovani signalu v us od spusteni ESP32 modulu

ArduinoFFT<double> FFT = ArduinoFFT<double>(spectrum, samplesIm, nSamples, samplingFreq);  // vytvoreni objektu tridy arduinoFFT, ktery bude pocitat spektrum signalu

void manageSwitch();
void printSamplingFreq();

void setup() {
  // kod bezici pouze jednou po resetu ESP32
  pinMode(ADCPin, INPUT);                    // nastaveni modu pinu ADC
  rotEncoder.attachHalfQuad(pinDT, pinCLK);  // nastaveni pinu DT a CLK pro ovladani 4-stavoveho enkoderu
  rotEncoder.setCount(indSamplingFreq);      // nastaveni pocatecniho stavu enkoderu
  pinMode(pinSW, INPUT_PULLUP);              // nastaveni modu pinu SW
  pinMode(pinLED, OUTPUT);                   // nastaveni modu pinu LED diody

  // zapnuti HW preruseni pri poklesu pinu SW z true na false, cimz bude zavolana funkce manageSwitch()
  attachInterrupt(digitalPinToInterrupt(pinSW), manageSwitch, FALLING);

  // zahajeni komunikace s displejem
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);  // 0x3C je adresa displeje v ramci I2C sbernice

  display.display();       // prvni zobrazeni pameti displeje, kde je logo Adafruit
  display.clearDisplay();  // smazani pameti displeje
  display.display();       // zobrazeni prazdne pameti, displej nic neukazuje
  //  display.setTextSize(1); // neni nutne nastavit velikost textu, vychozi velikost je 1, tedy znak ma 5x7 px
  display.setTextColor(WHITE);  // nastaveni barvy textu (nutne), jeste je mozne BLACK a INVERSE
}

void loop() {
  // kod bezici ve smycce
  actEncoderValue = rotEncoder.getCount();   // zjisteni aktualniho stavu enkoderu, zdrzeni asi 0,3 us
  if (actEncoderValue != indSamplingFreq) {  // enkoder byl otocen
    // omezeni rozsahu hodnoty enkoderu a nastaveni nove hodnoty ma vyznam jen pri prekoreceni intervalu 0-6
    // ve jmenu prehledneho kodu se vykonava vzdy pri otoceni enkoderu
    indSamplingFreq = constrain(actEncoderValue, 0, 6);  // omezeni rozsahu hodnot indexu na 0-6
    rotEncoder.setCount(indSamplingFreq);                // nastaveni enkoderu na aktualni hodnotu
    samplingFreq = allSamplingFreq[indSamplingFreq];     // aktualni vzorkovaci frekvence
    samplingPer = 1e6 / samplingFreq;                    // vypocet nove vzorkovaci periody v us
  }

  lastSwitchValInLoop = digitalRead(pinSW);             // zjisteni aktualniho stavu spinace, zdrzeni asi 0,25 us
  
  for (int i = 0; i < nSamples; i++) {                  // precteni 128 vzorku zvukovaho signalu
    startSamplTime = micros();                          // zjisteni casu precteni vzorku
    samplesRe[i] = analogRead(ADCPin);                  // cteni vzorku signalu
    samplesIm[i] = 0;                                   // imaginarni cast vzorku bude vzdy nulova
    while (micros() - startSamplTime < samplingPer) {}  // cekani dokud neubehne vzorkovaci perioda, potom bude precten dalsi vzorek
  }
  // preulozeni vzorku do promenne "spectrum", protoze si z ni trida arduinoFFT vzorky vezme a prepise ji spektrem
  for (int i = 0; i < nSamples; i++) {
    spectrum[i] = samplesRe[i];
  }
  // pocitani spektra
  FFT.dcRemoval();           // odstraneni stejnosmerne slozky signalu (samples - sum(samples)/nSamples)
  FFT.compute(FFT_FORWARD);  // vypocet komplexniho spektra, ktere bude mit delku 128 hodnot, tedy jako pocet vstupnich vzorku
  FFT.complexToMagnitude();  // vypocet absolutni hodnoty spektra, vysledek je v promenne "spectrum"

  for (int i = 0; i < nSamples; i++) {
    spectrumShow[i] = map(spectrum[i], 0, 10000, screenHeight - 1, 0);  // preskalovani hodnot spektra z rozsahu 0-1000 na 63-0
    spectrumShow[i] = constrain(spectrumShow[i], 0, screenHeight - 1);  // omezeni rozsahu spektra na 0-63 (nutne pokud v predchozim kroku byla vstupni hodnota vyssi nez 1000)
  }
  //////////////ZOBRAZENI VYSLEDKU //////////////
  display.clearDisplay();  // smazani pameti displeje
  if (showOption == 0) {   // zobrazit casovy prubeh signalu pomoci tecek
    for (byte i = 0; i < screenWidth; i++) {
      int YVal = map(samplesRe[i], 0, 4095, screenHeight - 1, 0);  // prepocitani hodnot vzorku z rozsahu 0-4095 na 63-0, signal z radaru ma mensi rozptyl nez z mikrofonu
      display.drawPixel(i, YVal, WHITE);                           // zobrazeni vzorku signalu jako jedotlivych bodu
    }
    display.setCursor(0, 56);  // popsani casove osy
    display.print("0ms");
    display.setCursor(49, 56);        // kota na pozici 50 pixelu
    display.print(samplingPer / 20);  // samplingPer*50/1e3, 50 pixelu, prevod z us ma ms
    display.print("ms");
    display.setCursor(99, 56);        // kota na pozici 100 pixelu
    display.print(samplingPer / 10);  // samplingPer*100/1e3
    display.print("ms");
  }

  if (showOption == 1) {  // zobrazeni jednostranneho spektra pomoci car spojujici hodnoty
    for (byte i = 0; i < screenWidth / 2 - 1; i++) {
      display.drawLine(i * 2, spectrumShow[i], i * 2 + 1, spectrumShow[i + 1], WHITE);  // (x1, y1, x2, y2, barva), polovina spektra ma 64 bodu, displej 128 sloupcu
    }
    display.setCursor(0, 8);  // popis frekvencni osy na 2. radku, ktera ma cela rozsah od DC do "samplingFreq"/2
    display.print("0Hz");
    display.setCursor(64, 8);              // polovina displeje, tedy 1/4 vzorkovaci frekvence
    display.print(samplingFreq / 4000.0);  // ctvrtina a prevod z Hz na kHz
    display.print("kHz");
    // zobrazeni osy rychlosti
    display.setCursor(0, 16);  // popis osy rychlosti na 3. radku
    display.print("0m/s");
    display.setCursor(64, 16);            //
    display.print(samplingFreq / 280.0);  // rychlost v pulce displeje (1/4 vzorkovaci frevence) v = fs*c0/8/f0 = fs/280
    display.print("m/s");
    for (byte i = 0; i < screenHeight; i = i + 3) {  // zobrazeni vertikalni cary teckovane v polovine displeje
      display.drawPixel(63, i, WHITE);
    }
  }
  printSamplingFreq();  // zobrazeni vzorkovaci frevence na 1. radku displeje
  display.display();

  ///////// kontrola, jestli pred senzorem dochazi k pohybu
  bool isTargetMoving = false;
  for (byte i = 0; i < nSamples / 2; i++) {
    isTargetMoving = isTargetMoving | (spectrumShow[i] < 32);  // kontrola prvni poloviny spektra jestli obsahuje spicku alespon pres polovinu displeje (32 px)
  }
  digitalWrite(pinLED, isTargetMoving);  // nastaveni stavu LED podle pritomnosti cile
}

void manageSwitch() {                               // obsluha preruseni zpusobena stiskem tlacitka
  if (millis() - lastTimeSwitch < 100) { return; }  // pokud doslo k preruseni pred mene nez 100 ms, nejspise se jedna jen o bouncing spinace
  if (lastSwitchValInLoop == true) {                // pokud byla hodnota v predchozim behu smycky loop() true, tak doslo ke stisku
    showOption++;
  }
  showOption = showOption % 2;  // zbytek po deleni 2, vysledek je vzdy 0 nebo 1
  lastTimeSwitch = millis();
}

void printSamplingFreq() {
  display.setCursor(0, 0);  // zobrazeni popisku na 1. radku
  display.print("fs=");
  display.print(samplingFreq / 1000.0);  // prevod z Hz na kHz
  display.print("kHz");
}
