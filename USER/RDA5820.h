#ifndef __RDA5820_H
#define __RDA5820_H

void RDA5820_WriteReg(uint8_t RegAddress, uint16_t Data);
uint16_t RDA5820_ReadReg(uint8_t RegAddress);

void RDA5820_Init(void);
uint16_t RDA5820_GetID(void);
uint16_t RDA5820_GetRSS(void);
uint16_t RDA5820_GetFRE(void);
void Rda5820RxMode(void);
void Rda5820VolSet(uint16_t vol);
void Rda5820BandSet(uint16_t band);
void Rda5820SpaceSet(uint16_t spc);
void Rda5820FreqSet(uint16_t freq);
uint16_t Rda5820FreqGet(void);
void RX_Fm(void);
void Rda5820MuteSet(uint16_t mute);
void Rda5820RssiSet(uint16_t rssi);
void RdaSeek(void);

#endif
