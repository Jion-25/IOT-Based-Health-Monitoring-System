//Blynk Files
#define BLYNK_TEMPLATE_ID "TMPLCS11AMU6"
#define BLYNK_DEVICE_NAME "Patient Monitoring System"
#define BLYNK_AUTH_TOKEN "nJm-ckSQi1qjKeeDSP8Mz3Ewz0n2jfCU"

//Headers
#include <Wire.h>
#include "MAX30100_PulseOximeter.h"
#define BLYNK_PRINT Serial
#include <Blynk.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include "Wire.h"

//Temperature sensor headers
#include <OneWire.h>
#include <DallasTemperature.h>
#include <NonBlockingDallas.h>  

//Average
#include <movingAvg.h>


//Wifi Data
char auth[] = "nJm-ckSQi1qjKeeDSP8Mz3Ewz0n2jfCU";             // Authentication Token Sent by Blynk
char ssid[] = "dipta";        //WiFi SSID
char pass[] = "d1234567";        //WiFi Password
 
// Connections : SCL PIN - D1 , SDA PIN - D2 , INT PIN - D0
//Max30100 Variables
PulseOximeter pox; 
int BPM, SpO2;
float temp;
uint32_t tsLastReport = 0;


//Temperature Files
#define ONE_WIRE_BUS 14                          //PIN of the Maxim DS18B20 temperature sensor
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature dallasTemp(&oneWire);
NonBlockingDallas sensorDs18b20(&dallasTemp);    //Create a new instance of the NonBlockingDallas class


//Times
#define REPORTING_PERIOD_MS 4000
#define TIME_INTERVAL 2000                      //Time interval among sensor readings [milliseconds]

//Checking Conditions
#define check_status 5000
uint32_t tsLastCheck = 0;
int check_period=5;

//Alert Variables
int count=0;
#define bpm_low 60
#define bpm_high 100
#define spo2_low 92
#define temp_low 96
#define temp_high 103


//Average
movingAvg avgBPM(100);
movingAvg avgSPO2(100); 

uint32_t tsLastAvg = 0;
#define do_avg 50


//Buzzer
const int buzzer =  12;

//Beat Detection
void onBeatDetected()
{
    //Serial.println("Beat Detected!");
}


 
void setup()
{
    Serial.begin(115200);
    Blynk.begin(auth, ssid, pass);
    pinMode(buzzer, OUTPUT);

    //Max30100 Initialization
    Serial.print("Initializing Pulse Oximeter..");
    if (!pox.begin())
    {
         Serial.println("FAILED");
         for(;;);
    }
    else
    {
         Serial.println("SUCCESS");
         pox.setOnBeatDetectedCallback(onBeatDetected);
    }



//Ds18b20 initialization
  //Initialize the sensor passing the resolution, unit of measure and reading interval [milliseconds]
  sensorDs18b20.begin(NonBlockingDallas::resolution_12, NonBlockingDallas::unit_C, TIME_INTERVAL);

  //Callbacks
  sensorDs18b20.onIntervalElapsed(handleIntervalElapsed);


avgBPM.begin();
avgSPO2.begin();

}
 
void loop()
{
    pox.update();//Max30100 Updates
    sensorDs18b20.update();//Temperature Sensor Updates
    Blynk.run();

    bpm_spo2();// Call Max30100 For data

    //Check Status After 5 second
     if (millis() - tsLastCheck > check_status)
    {
    alert();
    tsLastCheck = millis();
    }

}


//BPM and SPO2 Measurement Function
void bpm_spo2()
{


//Filtering
  if (millis() - tsLastAvg > do_avg) //Sampling-50ms ,1Data
  {
 BPM = avgBPM.reading(pox.getHeartRate()); //Moving averge BPM
 SpO2=avgSPO2.reading(pox.getSpO2());
      tsLastAvg = millis();
 }



 //BPM=pox.getHeartRate();
 //SpO2=pox.getSpO2();
 

    if (millis() - tsLastReport > REPORTING_PERIOD_MS)
    {            
        Serial.print("Heart rate:");
        Serial.print(BPM);
        Serial.print(" SpO2:");
        Serial.print(SpO2);
        Serial.println(" %");
 
        Blynk.virtualWrite(V5, BPM);
        Blynk.virtualWrite(V6, SpO2);

        tsLastReport = millis();
    }
}


//Temperature
//Invoked at every sensor reading (TIME_INTERVAL milliseconds)
void handleIntervalElapsed(float temperature, bool valid, int deviceIndex){
  temp=1.8*temperature+32;
  Serial.print(" temperature: ");
  Serial.print(temp);
  Serial.println(" °F");
  Blynk.virtualWrite(V7,temp);
}


void alert()
{
  String body ="None";//Email Body
  String Message1=String("Alert..Your Patients is in Critical Condition!!! Here is Details: ");
  String Message2=String("\n\n\nNormal Values are: ");
  String Message3=String("\nBPM: ")+bpm_low+" To "+ bpm_high;
  String Message4=String("\nSPO2 Above: ")+spo2_low+"%";
  String Message5=String("\nTemperature: ")+temp_low+" To "+ temp_high+"°F";
  String Message6=String("\n\nTake Action Please...Check your App for more information.");


if(BPM<bpm_low && BPM!=0||BPM>bpm_high||SpO2<spo2_low && SpO2!=0||temp>temp_high)
{
      count=count+1;
if(count==check_period){
  
//Value to Send email
String BPM_Level=String("\nBPM: ")+BPM;
String SPO2_Level=String("\nSPO2: ")+SpO2+"%";
String TEMP_Level=String("\nTemperature: ")+temp+"°F ";

body = Message1 + BPM_Level +SPO2_Level+TEMP_Level+Message2+Message3+Message4+Message5+Message6;
Serial.println(body);

digitalWrite(buzzer, HIGH); //Buzz if Critical condition
    count=0;
}
}
else { digitalWrite(buzzer, LOW);}



     if(body.equals("None")){Serial.println(body);}
      
     else
     {
       Serial.println(body);
       Blynk.logEvent("patients_condition",body);
       body ="None";
       Serial.println("----------------------------------");
     }
}
