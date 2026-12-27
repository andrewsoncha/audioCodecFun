#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include <complex.h>
#include"wav.h"
#include"fft.h"
#define EXAMPLE_WAV_FILE "examples/rejoice.wav"
#define WINDOW_N 2048 
#define QUANT_N 128 
#define ZERO_FREQ_N 2048 

float maxFFTVal, minFFTVal;
// #define ZERO_FREQ_N 0 
typedef unsigned char byte;

void quantizeLower(float* samples, int start, int end){
  cplx buf[WINDOW_N];
  for(int i=0;i<WINDOW_N;i++){
    if(i+start>end){
      buf[i] = 0;
    }
    else{
      float val = samples[i+start];
      buf[i] = val;
    }
  }

  fft(buf, WINDOW_N);
  // quantize low frequencies
  for(int i=0;i<ZERO_FREQ_N;i++){
    float real, img;
    real = creal(buf[i]);
    img = cimag(buf[i]);

    float beforeReal, beforeImg;
    beforeReal = real;
    beforeImg = img;
    // Quantize Real and Img Parts
    //real = (float)((int)(real*QUANT_N));
    //img = (float)((int)(img*QUANT_N));
    int realQuant = (int)(real/(WINDOW_N/2)*QUANT_N);
    int imgQuant = (int)(img/(WINDOW_N/2)*QUANT_N);
    real = (float)realQuant / QUANT_N * (WINDOW_N/2);
    img = (float)imgQuant / QUANT_N * (WINDOW_N/2);
    /*if(real != 0){
      printf("(%f %f) -> (%f %f)  \n", beforeReal, beforeImg, real, img);
    }
    */

    if(real<maxFFTVal){
      maxFFTVal = real;
    }
    if(real>minFFTVal){
      minFFTVal = real;
    }
    buf[i] = real + img*I;

    if(i > 0 && i < WINDOW_N /2){
      buf[WINDOW_N - i] = real - img * I;
    }
  }
  ifft(buf, WINDOW_N);
  for(int i=start;i<=end;i++){
    float realVal = creal(buf[i-start]);
    if(realVal>1.0){
      realVal = 1.0;
    }
    if(realVal<-1.0){
      realVal = -1.0;
    }
    samples[i] = realVal;
  }
}

int main(int argc, char** argv){
  wav *origWav;
  wav *resultWav;
  origWav = readWav("examples/rejoice.wav");
  float sineWin[WINDOW_N];
  maxFFTVal = 999999.0;
  minFFTVal = -999999.0;
  for(int i=0;i<WINDOW_N;i++){
    // hann[i] = 0.5 * (1.0 - cos(2.0 * M_PI * i / (float)(WINDOW_N -1)));
    sineWin[i] = sin((float)M_PI * i / (float)(WINDOW_N-1));
  }

  origWav = readWav(EXAMPLE_WAV_FILE);
  resultWav = dupWav(origWav);

  int channelN = origWav->header.dataFormatHeader.NbrChannels;
  float *resultSamples = malloc(sizeof(float)*origWav->sampleN);
  float currentWindow[WINDOW_N];
  float prevWindow[WINDOW_N];
    int sampleN = origWav->sampleN;
  memset(prevWindow, 0, WINDOW_N);
  for(int channelI=0;channelI<channelN;channelI++){
    float* samples = origWav->samples[channelI];
    for(int i=0;i<sampleN;i+=WINDOW_N/2){
      int start, end;
      start = i;
      end = i+WINDOW_N-1;
      end = end>sampleN-1?sampleN-1:end;
      for(int j=0;j<=end-start;j++){
        currentWindow[j] = samples[j+start];
      }

      for(int j=0;j<WINDOW_N;j++){
        currentWindow[j] *= sineWin[j];
      }
      quantizeLower(currentWindow, 0, end-start);

      for(int j=0;j<WINDOW_N;j++){
        currentWindow[j] *= sineWin[j];
      }

      if(start == 0){ // If first window
        // printf("start: %d  end: %d  prevStart: %d  prevEnd: %d  First window\n", start, end, -1, -1);
        for(int j=0;j<WINDOW_N/2;j++){
          resultSamples[j+start] = currentWindow[j];
        }
      }
      else if(start+WINDOW_N>=sampleN-1){ // If last window
        // printf("start: %d  end: %d  prevStart: %d  prevEnd: %d  Last window\n", start, end, start-WINDOW_N/2, start+WINDOW_N/2-1);
        for(int j=0;j<WINDOW_N/2;j++){
          resultSamples[j+start] = currentWindow[j] + prevWindow[j+WINDOW_N/2];
        }
        for(int j=WINDOW_N/2;j<WINDOW_N;j++){
          resultSamples[j+start] = currentWindow[j];
        }
      }
      else {
          for (int j = 0; j < WINDOW_N / 2; j++) {
            float value = currentWindow[j] + prevWindow[j + WINDOW_N / 2];
            resultSamples[start + j] = value;
          }
      }
      for(int j=0;j<WINDOW_N;j++){
        prevWindow[j] = currentWindow[j];
      }
    }
    memcpy(resultWav->samples[channelI], resultSamples, sizeof(float)*sampleN);
  }
  free(resultSamples);

  char outputFilePath[50];
  sprintf(outputFilePath, "%dFFTd.wav", WINDOW_N);
  FILE* outputFile = fopen(outputFilePath, "w");
  writeWav(outputFilePath, *resultWav);

  freeWav(resultWav);
  freeWav(origWav);
  printf("maxFFTVal: %f", maxFFTVal);
  printf("minFFTVal: %f", minFFTVal);
  return 0;
}
