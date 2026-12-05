#include<stdio.h>
#include<string.h>
#include"wav.h"
#define INPUT_WAV_FILE "examples/thereIsALight.wav"
#define OUTPUT_WAV_FILE "results/thereIsALight.wav"
#define INPUT_WAV_8_FILE "examples/thereIsALight.wav"
#define OUTPUT_WAV_8_FILE "results/thereIsALight.wav"
#define INPUT_WAV_FLOAT_FILE "examples/thereIsALight.wav"
#define OUTPUT_WAV_FLOAT_FILE "results/thereIsALight.wav"

int main(){
  wav *wav16Bit, *wav8Bit, *wavFloat;
  wav16Bit = readWav(INPUT_WAV_FILE);
  printf("done reading 16 int bit wav file %s\n", INPUT_WAV_FILE);
  writeWav(OUTPUT_WAV_FILE, *wav16Bit);
  printf("done writing 16 int bit wav file %s\n", OUTPUT_WAV_FILE);
  freeWav(wav16Bit);

  wav8Bit = readWav(INPUT_WAV_8_FILE);
  printf("done reading 8 int bit wav file %s\n", INPUT_WAV_8_FILE);
  writeWav(OUTPUT_WAV_8_FILE, *wav8Bit);
  printf("done writing 8 int bit wav file %s\n", OUTPUT_WAV_8_FILE);
  freeWav(wav16Bit);

  wavFloat = readWav(INPUT_WAV_FLOAT_FILE);
  printf("done reading 16 float bit wav file %s\n", INPUT_WAV_FLOAT_FILE);
  writeWav(OUTPUT_WAV_FLOAT_FILE, *wavFloat);
  printf("done writing 16 float bit wav file %s\n", OUTPUT_WAV_FLOAT_FILE);
  freeWav(wavFloat);

  return 0;
}
