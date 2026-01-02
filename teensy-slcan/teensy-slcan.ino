// -------------------------------------------------------------
// teensy-slcan for Teensy 3.x / 4.x
// -------------------------------------------------------------
#include <Arduino.h>
#include <FlexCAN_T4.h>

// --- CONFIGURATION ---
boolean slcan     = false;
boolean cr        = false;
boolean timestamp = true;
int CANBUSSPEED   = 250000;

static uint8_t hexval[17] = "0123456789ABCDEF";

// Choix de l'interface CAN
FlexCAN_T4<CAN2, RX_SIZE_256, TX_SIZE_16> myCan;

// --- PROTOTYPES ---
void slcan_ack() { Serial.write('\r'); }
void slcan_nack() { Serial.write('\a'); }

// --- ENVOI CAN (PC -> BUS) ---
void send_canmsg(char *buf, boolean rtrFlag) {
  if (!slcan) return;
  
  CAN_message_t outMsg;
  char idTemp[9];
  int dataStart;

  if (buf[0] == 't' || buf[0] == 'r') { // Standard ID (3 chars)
    strncpy(idTemp, &buf[1], 3);
    idTemp[3] = '\0';
    outMsg.id = strtol(idTemp, NULL, 16);
    outMsg.len = strtol((char[]){buf[4], '\0'}, NULL, 16);
    outMsg.flags.extended = 0;
    dataStart = 5;
  } else { // Extended ID (8 chars)
    strncpy(idTemp, &buf[1], 8);
    idTemp[8] = '\0';
    outMsg.id = strtol(idTemp, NULL, 16);
    outMsg.len = strtol((char[]){buf[9], '\0'}, NULL, 16);
    outMsg.flags.extended = 1;
    dataStart = 10;
  }

  outMsg.flags.remote = rtrFlag;
  for (int i = 0; i < outMsg.len; i++) {
    char hexByte[3] = { buf[dataStart + (i*2)], buf[dataStart + (i*2) + 1], '\0' };
    outMsg.buf[i] = strtol(hexByte, NULL, 16);
  }
  myCan.write(outMsg);
}

// --- COMMANDE SLCAN (PC -> TEENSY) ---
void pars_slcancmd(char *buf) {
  switch (buf[0]) {
    case 'O': slcan = true; myCan.begin(); myCan.setBaudRate(CANBUSSPEED); slcan_ack(); break;
    case 'C': slcan = false; slcan_ack(); break;
    case 't': case 'T': send_canmsg(buf, false); slcan_ack(); break;
    case 'r': case 'R': send_canmsg(buf, true); slcan_ack(); break;
    case 'Z':
      if (buf[1] == '1') timestamp = true;
      else if (buf[1] == '0') timestamp = false;
      slcan_ack();
      break;
    case 'S': // Configuration de la vitesse
      switch (buf[1]) {
        case '2': CANBUSSPEED = 50000;  slcan_ack(); break;
        case '3': CANBUSSPEED = 100000; slcan_ack(); break;
        case '4': CANBUSSPEED = 125000; slcan_ack(); break;
        case '5': CANBUSSPEED = 250000; slcan_ack(); break;
        case '6': CANBUSSPEED = 500000; slcan_ack(); break;
        case '8': CANBUSSPEED = 1000000; slcan_ack(); break;
        default: slcan_nack(); break;
      }
      break;
    case 'F': Serial.print("F00"); slcan_ack(); break;
    case 'V': Serial.print("V1234"); slcan_ack(); break;
    case 'N': Serial.print("N2208"); slcan_ack(); break;
    case 'l': cr = !cr; slcan_ack(); break;
    default: slcan_nack(); break;
  }
}

// --- TRANSFERT BUS -> PC ---
void xfer_can2tty() {
  CAN_message_t inMsg;
  if (slcan && myCan.read(inMsg)) {
    char outLine[64];
    int ptr = 0;

    // Type et ID (Gestion des zéros non significatifs)
    if (inMsg.flags.extended) {
      outLine[ptr++] = inMsg.flags.remote ? 'R' : 'T';
      ptr += sprintf(&outLine[ptr], "%08X", inMsg.id);
    } else {
      outLine[ptr++] = inMsg.flags.remote ? 'r' : 't';
      ptr += sprintf(&outLine[ptr], "%03X", inMsg.id);
    }

    // Longueur
    outLine[ptr++] = hexval[inMsg.len & 0xF];

    // Données
    if (!inMsg.flags.remote) {
      for (int i = 0; i < inMsg.len; i++) {
        ptr += sprintf(&outLine[ptr], "%02X", inMsg.buf[i]);
      }
    }

    // Timestamp (EA5F max pour 60000ms)
    if (timestamp) {
      uint16_t time_ms = millis() % 60000;
      ptr += sprintf(&outLine[ptr], "%04X", time_ms);
    }

    outLine[ptr++] = '\r';
    outLine[ptr] = '\0';
    Serial.print(outLine);
    if (cr) Serial.print('\n');
  }
}

// --- TRANSFERT PC -> BUS ---
void xfer_tty2can() {
  static char cmdbuf[32];
  static int cmdidx = 0;
  while (Serial.available()) {
    char val = Serial.read();
    if (val == '\r') {
      cmdbuf[cmdidx] = '\0';
      pars_slcancmd(cmdbuf);
      cmdidx = 0;
    } else if (cmdidx < 31) {
      cmdbuf[cmdidx++] = val;
    }
  }
}

void setup() {
  delay(1000);
  Serial.begin(2000000);
  
  myCan.begin();
  myCan.setBaudRate(CANBUSSPEED);
  
  // Affichage de contrôle au démarrage
  Serial.println(F("teensy-slcan ready"));
  Serial.print(F("Default Timestamp: ")); Serial.println(timestamp ? "ON" : "OFF");
}

void loop() {
  xfer_can2tty();
  xfer_tty2can();
}
