#ifndef SPEAKER_H
#define SPEAKER_H

void speaker_play(int frequency,int duration_ms);
void speaker_play_melody();
void speaker_timer_IRQHandler();

#endif