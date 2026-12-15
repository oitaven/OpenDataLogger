#pragma once
// Read-only microSD history API. Never call SD functions from an ISR.
// CSV files remain the durable source of truth; HTTP returns only a selected time window.

#if ODL_ENABLE_SD
static bool sdHistoryLine(File &file, char *line, size_t cap) {
  if (!file || !file.available() || cap < 2) return false;
  size_t used=0;
  bool any=false;
  while (file.available()) {
    const int c=file.read();
    if(c<0)break;
    any=true;
    if(c=='\n')break;
    if(c!='\r' && used+1<cap)line[used++]=(char)c;
  }
  line[used]=0;
  return any;
}
static bool sdHistoryFilename(const String &name) {
  if(name.length()!=11 || !name.startsWith("ODL") || !name.endsWith(".CSV"))return false;
  for(uint8_t i=3;i<7;++i)if(name[i]<'0'||name[i]>'9')return false;
  return true;
}
struct SDHistoryMeta {
  uint32_t anchorSeconds=0;
  uint32_t anchorMillis=0;
  uint32_t intervalMs=0;
  bool anchorAddedLater=false;
  uint8_t ids[CHANNELS]{};
  uint8_t count=0;
};
static void sdHistoryParseHeader(const char *line, SDHistoryMeta &meta) {
  if(strncmp(line,"# sample_ms=",12))return;
  meta.intervalMs=(uint32_t)strtoul(line+12,nullptr,10);
  const char *q=strstr(line,"epoch_anchor=");
  if(q)meta.anchorSeconds=(uint32_t)strtoul(q+13,nullptr,10);
  q=strstr(line,"clock_ms=");
  if(q)meta.anchorMillis=(uint32_t)strtoul(q+9,nullptr,10);
  q=strstr(line,"channels=");
  if(q){
    q+=9;
    while(*q && meta.count<CHANNELS){
      if(*q>='0'&&*q<='7')meta.ids[meta.count++]=(uint8_t)(*q-'0');
      ++q;
    }
  }
}
static bool sdHistoryParseTime(const char *line, const SDHistoryMeta &meta,
                               uint64_t &epochMs) {
  if((line[0]!='S'&&line[0]!='E')||line[1]!=';')return false;
  char *end=nullptr;
  const uint32_t uptime=(uint32_t)strtoul(line+2,&end,10);
  if(!end || *end!=';')return false;
  const uint32_t seconds=(uint32_t)strtoul(end+1,&end,10);
  // Event lines store a sequence counter, not Unix time. Use the same
  // monotonic-time anchor as sample lines to translate event times.
  if(meta.anchorSeconds){
    // A session never spans a reboot: recorded uptime_ms remains monotonic.
    // Once a trusted NTP/browser anchor appears in this same CSV, an early
    // uptime-only row can be placed retrospectively on the calendar timeline.
    // The original CSV is NOT rewritten; its 0 Unix seconds remain explicit.
    const int64_t result=(int64_t)meta.anchorSeconds*1000LL+
      (int32_t)(uptime-meta.anchorMillis);
    if(result<=0)return false;
    epochMs=(uint64_t)result;
  }else if(line[0]=='S'&&seconds>1700000000UL){
    epochMs=(uint64_t)seconds*1000ULL; // legacy file without clock anchor
  }else return false; // no trustworthy common clock across restarts
  return true;
}
// Portable 64-bit decimal output without printf long-long support requirements.
static void sdHistoryPrint64(Print &out, uint64_t value){
  char digits[21];size_t n=0;
  do{digits[n++]=(char)('0'+(value%10ULL));value/=10ULL;}while(value && n<sizeof(digits));
  while(n)out.write((uint8_t)digits[--n]);
}
static SDHistoryMeta sdHistoryReadMeta(File &file, bool fullClockScan=false) {
  SDHistoryMeta meta;
  file.seek(0);
  char line[220];
  for(uint8_t n=0;n<18&&sdHistoryLine(file,line,sizeof(line));++n){
    if(line[0]=='#')sdHistoryParseHeader(line,meta);
    if(line[0]=='S'&&line[1]==';')break;
  }
  // If logging began before NTP, a later trusted sample or # CLOCK marker
  // anchors the earlier uptime-only samples in this SAME uninterrupted boot.
  // This reconstruction is for catalogue/history presentation only, not a
  // modification to the raw CSV. A reboot always creates a new CSV.
  if(!meta.anchorSeconds){
    const uint32_t fileBytes=file.size();
    const uint32_t tailStart=fileBytes>4096?fileBytes-4096:0;
    file.seek(tailStart);
    if(tailStart)sdHistoryLine(file,line,sizeof(line)); // Skip partial row.
    while(sdHistoryLine(file,line,sizeof(line))){
      if(line[0]!='S'||line[1]!=';')continue;
      char *next=nullptr;
      const uint32_t uptime=(uint32_t)strtoul(line+2,&next,10);
      if(!next||*next!=';')continue;
      const uint32_t unixSeconds=(uint32_t)strtoul(next+1,nullptr,10);
      if(unixSeconds>1700000000UL){
        meta.anchorSeconds=unixSeconds;
        meta.anchorMillis=uptime;
        meta.anchorAddedLater=true;
      }
    }
    // A very short recording may contain # CLOCK but no later S line yet.
    // Look for a synchronisation marker in the tail as well.
    file.seek(tailStart);
    if(tailStart)sdHistoryLine(file,line,sizeof(line));
    while(sdHistoryLine(file,line,sizeof(line))){
      if(strncmp(line,"# CLOCK;",8))continue;
      char *end=nullptr;
      const uint32_t up=(uint32_t)strtoul(line+8,&end,10);
      if(!end||*end!=';')continue;
      const uint32_t sec=(uint32_t)strtoul(end+1,nullptr,10);
      if(sec>1700000000UL && (!meta.anchorSeconds || (int32_t)(up-meta.anchorMillis)<0)){
        meta.anchorSeconds=sec;meta.anchorMillis=up;meta.anchorAddedLater=true;
      }
    }
  }
  // Detailed history is explicitly user-requested. For a session created
  // without clock, find the FIRST later trusted anchor, even when it is no
  // longer in the last 4 KiB. Keep directory catalogues bounded and fast.
  if(fullClockScan && (!meta.anchorSeconds || meta.anchorAddedLater)){
    file.seek(0);
    uint32_t visited=0;
    while(sdHistoryLine(file,line,sizeof(line))){
      if((++visited%128)==0)serviceBackgroundDuringPage();
      uint32_t up=0,sec=0;
      if(!strncmp(line,"# CLOCK;",8)){
        char *end=nullptr;
        up=(uint32_t)strtoul(line+8,&end,10);
        if(end && *end==';')sec=(uint32_t)strtoul(end+1,nullptr,10);
      }else if(line[0]=='S'&&line[1]==';'){
        char *end=nullptr;
        up=(uint32_t)strtoul(line+2,&end,10);
        if(end && *end==';')sec=(uint32_t)strtoul(end+1,nullptr,10);
      }
      if(sec>1700000000UL){
        meta.anchorMillis=up;meta.anchorSeconds=sec;
        meta.anchorAddedLater=true;
        break;
      }
    }
  }
  return meta;
}
static void sdHistoryFindBounds(File &file,const SDHistoryMeta &meta,
                                uint64_t &startMs,uint64_t &endMs) {
  startMs=0;endMs=0;
  char line[220];file.seek(0);
  for(uint16_t n=0;n<24&&sdHistoryLine(file,line,sizeof(line));++n){
    if(line[0]=='S'&&sdHistoryParseTime(line,meta,startMs))break;
  }
  const uint32_t bytes=file.size();
  const uint32_t from=bytes>3072?bytes-3072:0;
  file.seek(from);
  if(from)sdHistoryLine(file,line,sizeof(line)); // skip partial line
  while(sdHistoryLine(file,line,sizeof(line))){
    uint64_t t;
    if(line[0]=='S'&&sdHistoryParseTime(line,meta,t))endMs=t;
  }
  if(!endMs)endMs=startMs;
}
#endif

// A bounded catalogue: returned in creation order, with time bounds derived
// from actual CSV records. The browser sorts the entries by start timestamp.
void sendSdCatalog(WiFiClient &client){
  BufferedHttpPrint out(client);headers(out,"application/json");
  out.print(F("{\"files\":["));
#if ODL_ENABLE_SD
  if(sdReady){
    File root=SD.open("/");
    bool first=true;
    if(root){
      uint16_t nfiles=0;
      while(nfiles<300 && !out.failed()){
        File f=root.openNextFile();
        if(!f)break;
        String name=f.name();
        if(!f.isDirectory()&&sdHistoryFilename(name)){
          ++nfiles;
          SDHistoryMeta meta=sdHistoryReadMeta(f);
          uint64_t beginning=0,end=0;
          sdHistoryFindBounds(f,meta,beginning,end);
          if(!first)out.print(',');
          first=false;
          out.print(F("{\"name\":"));jsonText(out,name.c_str());
          out.print(F(",\"bytes\":"));out.print(f.size());
          out.print(F(",\"start\":"));sdHistoryPrint64(out,beginning);
          out.print(F(",\"end\":"));sdHistoryPrint64(out,end);
          out.print(F(",\"intervalMs\":"));out.print(meta.intervalMs);
          out.print(F(",\"timePartial\":"));out.print(meta.anchorAddedLater?1:0);
          out.print(F(",\"ids\":["));
          for(uint8_t k=0;k<meta.count;++k){if(k)out.print(',');out.print(meta.ids[k]);}
          out.print(F("]}"));
          if((nfiles%8)==0)serviceBackgroundDuringPage();
        }
        f.close();
      }
      root.close();
    }
  }
#endif
  out.println(F("]}"));out.finish();
}

// A bounded window endpoint. The original CSV is never rewritten or reduced;
// only the Web transfer may be thinned. Every selected digital edge is sent.
void sendSdHistory(WiFiClient &client,const String &url){
#if ODL_ENABLE_SD
  const String fileName=param(url,"file");
  if(!sdReady||!sdHistoryFilename(fileName)){
    sendHttpError(client,"400 Bad Request","Invalid SD file");return;
  }
  const uint64_t fromMs=(uint64_t)strtoul(param(url,"from").c_str(),nullptr,10)*1000ULL;
  const uint64_t toMs=(uint64_t)strtoul(param(url,"to").c_str(),nullptr,10)*1000ULL;
  uint32_t stepMs=(uint32_t)strtoul(param(url,"step").c_str(),nullptr,10);
  if(toMs<=fromMs || toMs-fromMs>86400000ULL || stepMs>3600000UL){
    sendHttpError(client,"400 Bad Request","Window outside supported range");return;
  }
  if(stepMs<100)stepMs=100;
  if(sdLogging&&fileName==String(sdFilename)){sdFlush();sdFile.flush();}
  File file=SD.open(fileName.c_str(),FILE_READ);
  if(!file){sendHttpError(client,"404 Not Found","File not found");return;}
  SDHistoryMeta meta=sdHistoryReadMeta(file,true);
  file.seek(0);
  BufferedHttpPrint out(client);headers(out,"application/json");
  out.print(F("{\"file\":"));jsonText(out,fileName.c_str());
  out.print(F(",\"ids\":["));
  for(uint8_t k=0;k<meta.count;++k){if(k)out.print(',');out.print(meta.ids[k]);}
  out.print(F("],\"records\":["));
  bool first=true;
  uint64_t lastSample=0;
  uint16_t produced=0;
  bool limitHit=false;
  char line[228];
  uint32_t processed=0;
  while(!out.failed() && sdHistoryLine(file,line,sizeof(line))){
    if(++processed%128==0)serviceBackgroundDuringPage();
    uint64_t t;
    if(!sdHistoryParseTime(line,meta,t)||t<fromMs||t>toMs)continue;
    const bool sample=line[0]=='S';
    if(sample && lastSample && t<lastSample+(uint64_t)stepMs)continue;
    if(produced>=2200){limitHit=true;break;}
    if(!first)out.print(',');
    first=false;
    out.print('[');out.print(sample?F("\"S\","):F("\"E\","));
    sdHistoryPrint64(out,t);
    const char *q=line+2;
    for(uint8_t field=0;field<(sample?(uint8_t)(2+meta.count):5);++field){
      const char *end=strchr(q,';');
      if(!end)end=q+strlen(q);
      // Field zero is the uptime and field one is UTC seconds / edge sequence.
      // For samples skip uptime and Unix seconds; for edges skip uptime only.
      if((sample&&field>=2)||(!sample&&field>=1)){
        out.print(',');
        for(const char *k=q;k<end;++k)out.write((uint8_t)*k);
      }
      q=(*end==';')?end+1:end;
    }
    out.print(']');++produced;
    if(sample)lastSample=t;
  }
  out.print(F("],\"truncated\":"));out.print(limitHit?1:0);
  out.print(F(",\"sampleStepMs\":"));out.print(stepMs);
  out.println('}');out.finish();file.close();
#else
  (void)url;sendHttpError(client,"501 Not Implemented","SD disabled");
#endif
}
