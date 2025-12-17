//loads the wav sounds and generates beats and sounds to be play by the audio mixer
#ifndef BEATBOX_H
#define BEATBOX_H

#define BPM_MAX 300
#define BPM_MIN 40

//Sets up the beatbox
void beatBox_init(void);
//Closes the beatbox
void beatBox_cleanup(void);

//sets the beat selection
void setBeat(int beatNum);
//returns the current beat selection
int getBeatNum(void);
//returns the current BPM
int getBPM(void);
//sets the bpm
void setBPM(int newBPM);

//Plays base drum immediately
void playBase(void);
//Plays Hi Hat immediately
void playHiHat(void);
//Plays Snare drum immediately
void playSnare(void);

//Plays RockBeat immediately
void loadRockBeat(void);
//Plays TomTomBeat immediately
void loadTomTomBeat(void);

#endif