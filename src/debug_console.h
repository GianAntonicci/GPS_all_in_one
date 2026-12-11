#pragma once
// Console de debug pela Serial USB.
// Comandos: ping | msg <texto> | pos <lat> <lon> | gps | sensors | imu axes | status
void consolePoll();  // só lê comandos; os eventos do rádio são consumidos pela UI

struct RadioEvt;
void consolePrintEvent(const RadioEvt& e);  // imprime um evento do rádio (debug)
