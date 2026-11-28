#include "bambu_tag.h"  // v1.00 2026-11-28 — test su PC, vedi firmware/test/run_host_test.sh
using namespace esphome::pn532::bambu;
static int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL %s\n",#c);fails++;} }while(0)
int main(){
  uint8_t uid[4]={0x04,0xA1,0xB2,0xC3}; uint8_t k[16][6];
  CHECK(derive_keys_a(uid,4,k));
  char h[13]; snprintf(h,13,"%02X%02X%02X%02X%02X%02X",k[0][0],k[0][1],k[0][2],k[0][3],k[0][4],k[0][5]); CHECK(!strcmp(h,"2235AEC2322C"));
  snprintf(h,13,"%02X%02X%02X%02X%02X%02X",k[1][0],k[1][1],k[1][2],k[1][3],k[1][4],k[1][5]); CHECK(!strcmp(h,"BF605B2807A0"));
  // blocchi sintetici: PLA Basic, arancione FF6A13FF, 1000 g, 1.75 mm float32, hotend 190-230
  uint8_t b1[16]={'A','0','0','-','K','0',0,0,'G','F','A','0','0',0,0,0};
  uint8_t b2[16]={'P','L','A'}; uint8_t b4[16]={'P','L','A',' ','B','a','s','i','c'};
  uint8_t b5[16]={0xFF,0x6A,0x13,0xFF,0xE8,0x03,0,0}; float d=1.75f; memcpy(b5+8,&d,4);
  uint8_t b6[16]={55,0,8,0, 0,0, 55,0, 230,0, 190,0};
  BambuTag t; CHECK(parse_blocks(b1,b2,b4,b5,b6,t));
  CHECK(t.material_id=="GFA00" && t.type=="PLA" && t.detailed_type=="PLA Basic" && t.weight_g==1000 && t.hotend_min==190 && t.hotend_max==230 && t.bed_temp==55 && t.diameter_mm==1.75f);
  std::string j=to_openspool_json(t); puts(j.c_str());
  CHECK(j.find("\"color_hex\":\"FF6A13FF\"")!=std::string::npos);
  // float64
  double dd=1.75; uint8_t b5d[16]={0xFF,0x6A,0x13,0xFF,0xE8,0x03,0,0}; memcpy(b5d+8,&dd,8);
  BambuTag t2; CHECK(parse_blocks(b1,b2,b4,b5d,b6,t2)); CHECK(t2.diameter_mm==1.75f);
  // tag non valido (blocchi a zero)
  uint8_t z[16]={0}; BambuTag t3; CHECK(!parse_blocks(z,z,z,z,z,t3));
  printf(fails?"TEST FALLITI\n":"TUTTI OK\n"); return fails;
}
