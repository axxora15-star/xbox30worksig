#pragma once
const int SW=160, SH=120;
void gameInit();
void gameUpdate(float stickX, bool jumpPressed, float dt);
void gameDraw(unsigned char* fb); // SW*SH palette indices
