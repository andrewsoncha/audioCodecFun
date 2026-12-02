#include<stdio.h>
#include<stdlib.h>

enum sampleTypes{
  uint8,
  int16,
  float16
}

typedef struct _RIFFHeader {
  char FileTypeBlocID[4]; // Identifier « RIFF »  (0x52, 0x49, 0x46, 0x46)
  int FileSize; // Overall file size minus 8 bytes
  char FileFormatID[4]; // Format = « WAVE »  (0x57, 0x41, 0x56, 0x45) } RIFFHeader;
}

typedef struct _DataFormatHeader {
  char FormatBlocID[4]; // Identifier « fmt␣ »  (0x66, 0x6D, 0x74, 0x20)
  int BlocSize; // Chunk size minus 8 bytes, which is 16 bytes here  (0x10)
  short AudioFormat; // Audio format (1: PCM integer, 3: IEEE 754 float)
  short NbrChannels; // Number of Number of channels
  int Frequency; // Sample rate (in hertz)
  int BytePerSec; // Number of bytes to read per second (Frequency * BytePerBloc);
  short BytePerBloc; // Number of bytes per block (NbrChannels * BitsPerSample / 8)
  short BitsPerSample; // Number of bits per sample
} DataFormatHeader;

typedef struct _wavHeader {
  RIFFHeader riffHeader;
  DataFormatHeader dataFormatHeader;
} wavHeader;

typedef struct _wav {
  wavHeader header;
  sampleTypes sampleType;
  int sampleN;
  int samplePartSize;
  float** samples;
} wav;

wav* readWav(char* filePath){
  wav* result;
  FILE* file;
  size_t readSize;
  result = malloc(sizeof(wav));
  file = fopen(filePath, "rb");
  if(file==NULL){
    printf("wav.h readWav error reading file %s!\n", filePath);
    return NULL;
  }
  readSize = fread(&(result->header), sizeof(wavHeader), 1, file);

  int samplePartSize = result->header.riffHeader.FileSize - sizeof(wavHeader)+8;

  int channelN = result->header->NbrChannels;
  int sampleN = samplePartSize / channelN / channelN;
  result->sampleN = sampleN;
  samples = malloc(sizeof(float*)*channelN);
  for(int i=0;i<channelN;i++){
    samples[i] = malloc(sizeof(float)*sampleN);
  }
  char dataStart[4];
  fread(dataChunk, 1, 4, file);
  if(!(dataStart[0]=='D'&&dataStart[1]=='A'&&dataStart[2]=='T'&&dataStart[3]=='A')&!(dataStart[0]=='d'&&dataStart[1]=='a'&&dataStart[2]=='t'&&dataStart[3]=='a')){
    printf("wav.h readWav error! Start of Data chunk did not start with \"DATA\" or \"data\"!\n");
    free(result);
    for(int i=0;i<channelN;i++){
      free(samples[i]);
    }
    free(samples);
    fclose(file);
    return NULL;
  }
  fwrite(&samplePartSize, 4, 1, file);
  result->samplePartSize = samplePartSize;
  switch(result->header->AudioFormat){
    case 1: // Audio Format == 1: PCM integer
      switch(result->header.BitsPerSample){
        case 8:
          result->sampleType = uint8;
          unsigned char* readBuff = malloc(sizeof(unsigned char)*samplePartSize);
          fread(readBuff, 1, samplePartSize, file);
          for(int sampleI=0;sampleI<sampleN;sampleI++){
            for(int channelI=0;channelI<channelN;channelI++){
              unsigned char byteSample = readBuff[sampleI*channelN+channelI];
              samples[channelI][sampleI] = (byteSample-128)/128;
            }
          }
          free(readBuff);
          break;
        case 16:
          result->sampleType = int16;
          short* readBuff = malloc(sizeof(short)/2*samplePartSize);
          fread(readBuff, 1, samplePartSize, file);
          for(int sampleI=0;sampleI<sampleN;sampleI++){
            for(int channelI=0;channelI<channelN;channelI++){
              short shortSample = readBuff[sampleI*channelN+channelI];
              samples[channelI][sampleI] = shortSample/32767.0;
            }
          }
          free(readBuff);
          break;
        default:
          printf("wav.h readWav error! BitsPerSample is not 8 nor 16! We don't know what this is!\n");
          free(samples);
          fclose(file);
          return NULL;
          break;
      }
      break;
    case 3: // Audio Format == 3: IEEE 754 float
      result->sampleType = float16;
      float* readBuffer = malloc(sizeof(float)*samplePartSize);
      fread(readBuffer, samplePartSize, 1, file);
      for(int sampleI=0;sampleI<sampleN;sampleI++){
        for(int channelI=0;channelI<channelN;channelI++){
          samples[channelI][sampleI] = readBuffer[sampleI*channelN + channelI]; 
        }
      }
      free(readBuffer);
  }
  result->samples = samples;
  fclose(file);
  return result;
}

void writeWav(char* filePath, wav wavToWrite){
  FILE* file;
  file = fopen(filePath, "wb");
  if(file==NULL){
    printf("wav.h writeWav unable to write to file %s!\n", filePath);
  }

  fwrite(wavToWrite.header, sizeof(wavHeader), 1, file);
  fwrite("data", 4, 1, file);
  fwrite(wavToWrite.samplePartSize, 4, 1, file);
  int sampleN = wavToWrite.sampleN;
  int channelN = wavToWrite.header.NbrChannels;
  switch(wavToWrite.sampleType){
    case uint8:
      unsigned char* writeBuff = malloc(wavToWrite.samplePartSize);
      for(int sampleI=0;sampleI<sampleN;sampleI++){
        for(int channelI=0;channelI<channelN;channelI++){
          unsigned char writeVal = (unsigned char)((wavToWrite.samples[channelI][sampleI]+1.0f)*128);
          writeBuff[sampleI*channelN + channelI] = writeVal;
        }
      }
      fwrite(writeBuff, wavToWrite.samplePartSize, 1, file);
      free(writeBuff);
      break;
    case int16:
      short* writeBuff = malloc(wavToWrite.samplePartSize);
      for(int sampleI=0;sampleI<sampleN;sampleI++){
        for(int channelI=0;channelI<channelN;channelI++){
          short writeVal = (short)((wavToWrite.samples[channelI][sampleI])*32767.0);
          writeBuff[sampleI*channelN + channelI] = writeVal;
        }
      }
      fwrite(writeBuff, wavToWrite.samplePartSize, 1, file);
      free(writeBuff);
      break;
    case float16:
      float* writeBuff = malloc(wavToWrite.samplePartSize);
      for(int sampleI=0;sampleI<sampleN;sampleI++){
        for(int channelI=0;channelI<channelN;channelI++){
          writeBuff[sampleI*channelN + channelI] = wavToWrite.samples[channelI][sampleI];
        }
      }
      fwrite(writeBuff, wavToWrite.samplePartSize, 1, file);
      free(writeBuff);
      break;
  }
  fclose(file);
}

void freeWav(wav* wavObj){
  for(int i=0;i<wavObj.channelN;i++){
    free(wavObj->samples[i]);
  }
  free(wavObj->samples);
  free(wavObj);
}
