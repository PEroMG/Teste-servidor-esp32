#include <WiFi.h>

#define ssid "Julia"
#define pass "Dessa2003"

WiFiServer server(80);
int luminosidade = 50;
bool ligado = true;


constexpr int pinoLED = 18;  // Pino GPIO
constexpr int canal = 0;      // Canal PWM
constexpr int frequencia = 5000;
constexpr int resolucao = 8;  // 8 bits (0-255)

constexpr int max_value_pwm(int resol){
  return (1 << resol) - 1;
}


void setup() {
  Serial.begin(115200);

  while(!(bool)Serial){delay(10);}

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); 
    Serial.println("Tring to connect");
  }

  Serial.print("conected: ");

  Serial.println(WiFi.localIP());

  server.begin();

  
  ledcAttach(pinoLED, frequencia, resolucao);     

  ledcWrite(pinoLED,  luminosidade * max_value_pwm(resolucao) / 100 );      
}

void loop() {
  WiFiClient client = server.available();

  String request;

  
  if(!(bool)client){return;}
  
  while(client.connected()){
    
    if (client.available()) {
      char c = client.read();
      request += c;
      if (c == '\n') break;
    }
  }

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println();

  Serial.println(request);

// por algum motivo a indicacao de ativo so aparece quando esta ligado, entao so liga o ativo
  int index; 


  if(request.indexOf("mudar_luminosidade") >= 0){
    index = request.indexOf("ativo=on");
    ligado = (index >= 0);

    index = request.indexOf("pow");
    if(index >= 0){
      // pow= tem 4 letras
      index += 4;
  
      luminosidade = 0;
      while(isDigit(request[index])){
        luminosidade = (request[index] - '0') + luminosidade * 10;
        ++index;
      }

    
    }

    if(ligado){
      ledcWrite(pinoLED,  luminosidade * max_value_pwm(resolucao) / 100 ); 
    }else{
      ledcWrite(pinoLED, 0); 
    } 
  }
  

  
  
  Serial.print("Ligado: "); Serial.print(ligado); Serial.print(" luminosidade:"); Serial.println(luminosidade);
  request = "";
  
  client.print("<html><body> <h1>controle de luz, luz atual: ");
  client.print(luminosidade);
  client.print("%</h1> <form action=\"/mudar_luminosidade\" method=\"GET\"> <input type = \"checkbox\" name = \"ativo\"");
  if(ligado){ client.print("checked>"); }else{ client.print(">"); }

  client.print("<input type = \"number\" name = \"pow\" value = \"50\" min = \"0\" max = \"100\">");
  client.print("<input type = \"submit\" value = \"mudar\"></form> </body></html>");

  client.stop();
}
