// -------------------------------------------------------------
// teensy-slcan for Teensy 3.2/5/6 CAN bus - VERSION CORRIGÉE
// -------------------------------------------------------------
// Requires FlexCAN library by Collin Kidder
// From https://github.com/collin80/FlexCAN_Library
//
#include <Arduino.h>
#include <FlexCAN_T4.h>
#include <SPI.h>

boolean slcan     = false;
boolean cr        = false;
boolean timestamp = false;

int CANBUSSPEED = 250000;

static uint8_t hexval[17] = "0123456789ABCDEF";

void slcan_ack();
void slcan_nack();

//FlexCAN_T4<CAN1, RX_SIZE_256, TX_SIZE_16> myCan;
FlexCAN_T4<CAN2, RX_SIZE_256, TX_SIZE_16> myCan;
//FlexCAN_T4<CAN3, RX_SIZE_256, TX_SIZE_16> myCan;

//----------------------------------------------------------------

void send_canmsg(char *buf, boolean rtrFlag) {
  if (!slcan) return;  // Vérification ajoutée
  
  CAN_message_t outMsg;
  int msg_id = 0;
  int msg_len = 0;
  
  // Détection du type de frame (standard ou extended)
  if (buf[0] == 't' || buf[0] == 'r') {
    // Standard frame (11-bit ID)
    sscanf(&buf[1], "%03x", &msg_id);
    sscanf(&buf[4], "%01x", &msg_len);
    outMsg.flags.extended = 0;
    
    // Parse des données à partir de la position 5
    for (int i = 0; i < msg_len; i++) {
      int candata = 0;
      sscanf(&buf[5 + (i*2)], "%02x", &candata);
      outMsg.buf[i] = candata;
    }
  } else if (buf[0] == 'T' || buf[0] == 'R') {
    // Extended frame (29-bit ID)
    sscanf(&buf[1], "%08x", &msg_id);
    sscanf(&buf[9], "%01x", &msg_len);
    outMsg.flags.extended = 1;
    
    // Parse des données à partir de la position 10
    for (int i = 0; i < msg_len; i++) {
      int candata = 0;
      sscanf(&buf[10 + (i*2)], "%02x", &candata);
      outMsg.buf[i] = candata;
    }
  }
  
  outMsg.id = msg_id;
  outMsg.len = msg_len;
  outMsg.flags.remote = rtrFlag;
  
  myCan.write(outMsg);
}

// -------------------------------------------------------------
void pars_slcancmd(char *buf)
{                           // LAWICEL PROTOCOL
  switch (buf[0]) {
    case 'O':               // OPEN CAN
      slcan = true;
      myCan.begin();
      myCan.setBaudRate(CANBUSSPEED);
      slcan_ack();
      break;
      
    case 'C':               // CLOSE CAN
      slcan = false;
      slcan_ack();
      break;
      
    case 't':               // send std frame
      send_canmsg(buf, false);
      slcan_ack();
      break;
      
    case 'T':               // send ext frame
      send_canmsg(buf, false);
      slcan_ack();
      break;
      
    case 'r':               // send std rtr frame
      send_canmsg(buf, true);
      slcan_ack();
      break;
      
    case 'R':               // send ext rtr frame
      send_canmsg(buf, true);
      slcan_ack();
      break;
      
    case 'Z':               // ENABLE TIMESTAMPS
      switch (buf[1]) {
        case '0':           // TIMESTAMP OFF  
          timestamp = false;
          slcan_ack();
          break;
        case '1':           // TIMESTAMP ON
          timestamp = true;
          slcan_ack();
          break;
        default:
          slcan_nack();
          break;
      }
      break;
      
    case 'M':               // set ACCEPTANCE CODE ACn REG
      slcan_ack();
      break;
      
    case 'm':               // set ACCEPTANCE CODE AMn REG
      slcan_ack();
      break;
      
    case 's':               // CUSTOM CAN bit-rate
      slcan_nack();
      break;
      
    case 'S':               // CAN bit-rate
      switch (buf[1]) {
        case '0': // 10k  
          slcan_nack();
          break;
        case '1': // 20k
          slcan_nack();
          break;
        case '2': // 50k
          CANBUSSPEED = 50000;
          slcan_ack();
          break;
        case '3': // 100k
          CANBUSSPEED = 100000;
          slcan_ack();
          break;
        case '4': // 125k
          CANBUSSPEED = 125000;
          slcan_ack();
          break;
        case '5': // 250k
          CANBUSSPEED = 250000;
          slcan_ack();
          break;
        case '6': // 500k
          CANBUSSPEED = 500000;
          slcan_ack();
          break;
        case '7': // 800k
          slcan_nack();
          break;
        case '8': // 1000k
          CANBUSSPEED = 1000000;
          slcan_ack();
          break;
        default:
          slcan_nack();
          break;
      }
      break;
      
    case 'F':               // STATUS FLAGS
      Serial.print("F00");
      slcan_ack();
      break;
      
    case 'V':               // VERSION NUMBER
      Serial.print("V1234");
      slcan_ack();
      break;
      
    case 'N':               // SERIAL NUMBER
      Serial.print("N2208");
      slcan_ack();
      break;
      
    case 'l':               // (NOT SPEC) TOGGLE LINE FEED ON SERIAL
      cr = !cr;
      slcan_nack();
      break;
      
    case 'h':               // (NOT SPEC) HELP SERIAL
      printHelp();
      slcan_nack();
      break;
      
    default:
      slcan_nack();
      break;
  }
}

//----------------------------------------------------------------

void printHelp() {
  Serial.println();
  Serial.println(F("=== TEENSY SLCAN INTERFACE ==="));
  Serial.println();
  Serial.println(F("Commands:"));
  Serial.println(F("O\t\tOpen CAN channel"));
  Serial.println(F("C\t\tClose CAN channel"));
  Serial.println(F("tiiildd...\tSend std frame (11-bit ID)"));
  Serial.println(F("TiiiiiiiilDD...\tSend ext frame (29-bit ID)"));
  Serial.println(F("riiil\t\tSend std RTR frame"));
  Serial.println(F("Riiiiiiiil\tSend ext RTR frame"));
  Serial.println(F("Z0/Z1\t\tTimestamp OFF/ON"));
  Serial.println(F("Sn\t\tSet bitrate (n=2:50k, 3:100k, 4:125k, 5:250k, 6:500k, 8:1M)"));
  Serial.println(F("F\t\tRead status flags"));
  Serial.println(F("V\t\tFirmware version"));
  Serial.println(F("N\t\tSerial number"));
  Serial.println(F("h\t\tThis help"));
  Serial.println(F("l\t\tToggle line feed"));
  Serial.println();
  Serial.print(F("Current Status: "));
  Serial.print(F("CAN="));
  Serial.print(slcan ? F("ON") : F("OFF"));
  Serial.print(F(", Speed="));
  Serial.print(CANBUSSPEED/1000);
  Serial.print(F("k, Timestamp="));
  Serial.print(timestamp ? F("ON") : F("OFF"));
  Serial.print(F(", CR="));
  Serial.println(cr ? F("ON") : F("OFF"));
}

//----------------------------------------------------------------

void slcan_ack()
{
  Serial.write('\r');
}

//----------------------------------------------------------------

void slcan_nack()
{
  Serial.write('\a');
}

// -------------------------------------------------------------

void xfer_tty2can()
{
  static char cmdbuf[64];  // Augmenté pour gérer les frames extended
  static int cmdidx = 0;
  
  while (Serial.available()) {
    char val = Serial.read();
    
    if (val == '\r' || val == '\n') {
      if (cmdidx > 0) {
        cmdbuf[cmdidx] = '\0';
        pars_slcancmd(cmdbuf);
        cmdidx = 0;
      }
    } else if (cmdidx < sizeof(cmdbuf) - 1) {
      cmdbuf[cmdidx++] = val;
    } else {
      // Buffer overflow
      slcan_nack();
      cmdidx = 0;
    }
  }
}

// -------------------------------------------------------------

void xfer_can2tty()
{
  if (!slcan) return;  // Ne rien faire si SLCAN n'est pas actif
  
  CAN_message_t inMsg;
  
  // Lire le message CAN s'il est disponible
  if (!myCan.read(inMsg)) {
    return;  // Pas de message disponible
  }
  
  // Ignorer les messages avec ID=0 (messages invalides)
  if (inMsg.id == 0) {
    return;
  }
  
  String command = "";
  command.reserve(32);  // Réserver de l'espace pour éviter les réallocations
  
  // Construction du message selon le type de frame
  if (inMsg.flags.extended) {
    // Extended frame (29-bit ID)
    command += (inMsg.flags.remote) ? 'R' : 'T';
    
    // Formatter l'ID sur 8 caractères hex
    for (int i = 28; i >= 0; i -= 4) {
      command += (char)hexval[(inMsg.id >> i) & 0xF];
    }
  } else {
    // Standard frame (11-bit ID)
    command += (inMsg.flags.remote) ? 'r' : 't';
    
    // Formatter l'ID sur 3 caractères hex
    command += (char)hexval[(inMsg.id >> 8) & 0xF];
    command += (char)hexval[(inMsg.id >> 4) & 0xF];
    command += (char)hexval[inMsg.id & 0xF];
  }
  
  // Ajouter la longueur
  command += (char)hexval[inMsg.len & 0xF];
  
  // Ajouter les données
  for (int i = 0; i < inMsg.len; i++) {
    command += (char)hexval[inMsg.buf[i] >> 4];
    command += (char)hexval[inMsg.buf[i] & 0xF];
  }
  
  // Ajouter le timestamp si activé
  if (timestamp) {
    unsigned long time_now = millis() % 60000;  // Modulo 60000 pour rester sur 4 digits hex
    command += (char)hexval[(time_now >> 12) & 0xF];
    command += (char)hexval[(time_now >> 8) & 0xF];
    command += (char)hexval[(time_now >> 4) & 0xF];
    command += (char)hexval[time_now & 0xF];
  }
  
  // Envoyer la commande
  Serial.print(command);
  Serial.write('\r');
  
  if (cr) {
    Serial.write('\n');
  }
}

// -------------------------------------------------------------

void setup(void)
{
  delay(1000);
  
  Serial.begin(2000000);
  Serial.println(F("================================="));
  Serial.println(F("TEENSY SLCAN INTERFACE v2.0"));
  Serial.println(F("================================="));
  Serial.print(F("Default speed: "));
  Serial.print(CANBUSSPEED);
  Serial.println(F(" bps"));
  Serial.println(F("Type 'h' for help"));
  Serial.println(F("Use 'O' to open CAN channel"));
  Serial.println();
  
  // Initialiser le CAN mais ne pas l'ouvrir automatiquement
  myCan.begin();
  myCan.setBaudRate(CANBUSSPEED);
  
  // S'assurer que SLCAN est fermé au démarrage
  slcan = false;
}

// -------------------------------------------------------------

void loop(void)
{
  xfer_can2tty();
  xfer_tty2can();
}
