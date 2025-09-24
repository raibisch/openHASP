## my_custom.cpp

<pre>
#include "DS18B20.h"
#define ONE_WIRE_BUS       1   (port 1, not used PK2 in my ESP32-4848S040)
OneWire oneWire(ONE_WIRE_BUS);
DS18B20 sensor(&oneWire);
float Tem18B20;

void custom_setup()
{
    sensor.begin();
}

void custom_every_5seconds()
{
if (sensor.isConversionComplete())
            {
         //   Serial.print("Temp:-------> ");
            Tem18B20 = sensor.getTempC();
         //   Serial.println(Tem18B20);

            page=1;   //my page
            id = 40;    // my label
            lv_obj_t* MyTT = hasp_find_obj_from_page_id(page, id);
                  if(MyTT) //return; // object doesn't exist
                        lv_label_set_text_fmt(MyTT,"#F09080 %0.1f°C", Tem18B20 ); 
            }
sensor.requestTemperatures();    // reverse order to sensor.getTempC() , no need to wait
}
</pre>
