// SPDX-License-Identifier: Apache-2.0
// Both models are estimated directly from at most eight events. All scratch
// storage is bounded and used only at bar boundaries.
namespace {
// Extra permitted attacks, chordal accents, maximum melodic leap, number of
// supporting voices. The four existing style grids supply the primary pulses.
struct ReplyStyle {uint16_t extra, accents; uint8_t leap, voices;};
constexpr ReplyStyle replies[jamStyleCount]={
  {0x0444,0x0101,5,2}, // Lo-fi: late pickups, relaxed blocks
  {0x4040,0x1010,7,2}, // Swing: short answering chords
  {0x0100,0x0101,5,2}, // Ambient: long, spaced attacks
  {0x4444,0x1010,7,1}, // Bluegrass: offbeat double stops
  {0x4088,0x4089,5,2}, // Bossa: anticipated chord attacks
  {0x4444,0x0101,12,1},// Chip: wide arpeggios, octave support
  {0x4444,0x0111,12,1},// Synthwave: regular subdivisions and fifths
  {0x4488,0x0409,5,2}, // R&B: syncopated, close voicings
  {0x4040,0x1111,7,1}, // Rock: fifths on accented hits
  {0x4440,0x0111,5,2}, // Pop: compact triads
  {0x0440,0x0101,7,1}, // Chinese: sparse open answers
  {0x0040,0x0101,5,1}, // Miyako: space between plucked pairs
  {0x0440,0x1011,7,1}, // Americana: alternating double stops
  {0x4040,0x1011,7,1}, // Blues: shuffle and double stops
  {0x0404,0x0101,5,1}, {0x4040,0x1041,7,1}, {0x0440,0x0101,5,2}
};
uint16_t replyTones(const JamChord& chord){
  uint16_t mask=1;
  // Keep an actual major/minor triad or a consonant subset of an altered chord.
  // With suspended chords choose the fifth, or the fourth when no fifth exists.
  const int intervals[]={3,4,7};
  for(int interval:intervals) if(chord.contains(chord.root+interval)) mask|=1u<<interval;
  if(mask==1 && chord.contains(chord.root+5)) mask|=1u<<5;
  if((mask==1 || mask==17) && chord.contains(chord.root+9)) mask|=1u<<9;
  return mask;
}
bool fitsReply(uint16_t tones,int root,int n){return (tones>>((n-root+120)%12))&1;}
int nearestReply(uint16_t tones,int root,int target,int low,int high){
  int chosen=low,best=999;
  for(int n=low;n<=high;++n) if(fitsReply(tones,root,n) && magnitude(n-target)<best){
    best=magnitude(n-target);chosen=n;
  }
  return chosen;
}
int onsetGap(int start,int next,int period) {
  int gap=(next-start+period)%period;
  return gap?gap:period;
}
int rootWeight(int value) {
  // floor(sqrt(value * 16)); the common scale cancels in the lottery.
  int lo=0,hi=64;
  while(lo+1<hi){
    int mid=(lo+hi)/2;
    if(mid*mid<=16*value) lo=mid; else hi=mid;
  }
  return lo;
}
}

void Jam::seedChains(const MotifNote* source,int count,int period) {
  intervalDepth_=previousGap_=0;
  if(!count) return;
  previousGap_=onsetGap(source[count-1].step,source[0].step,period);
  for(int i=1;i<count;++i){
    olderInterval_=previousInterval_;
    previousInterval_=int(source[i].note)-source[i-1].note;
    if(intervalDepth_<2) ++intervalDepth_;
  }
}

void Jam::chainRhythm(const MotifNote* source,int count,int period,int phase,int carry) {
  for(auto& hit:lead_) hit={};
  const int barStart=period==32 && phase%2?16:0;
  int step=16;
  for(int i=0;i<count;++i) if(source[i].step/16==barStart/16 && source[i].step%16<step)
    step=source[i].step%16;
  if(step==16) return;
  const auto& rule=replies[status_.style];
  const uint16_t skeleton=phrasing[status_.style][phase];
  const uint16_t allowed=skeleton|rule.extra;
  if(step<carry) step=carry;
  while(step<16 && !on(allowed,step)) ++step;
  while(step<16){
    unsigned weights[33]={};
    int exemplar=0,best=-1;
    for(int i=0;i<count;++i){
      int prev=(i+count-1)%count,next=(i+1)%count;
      int incoming=onsetGap(source[prev].step,source[i].step,period);
      int gap=onsetGap(source[i].step,source[next].step,period);
      int support=1;
      if(incoming==previousGap_) support+=3;
      if((source[i].step%4)==step%4) support+=3;
      if(source[i].step%16==step) support+=5;
      weights[gap]+=support;
      if(support>best){best=support;exemplar=i;}
    }
    // Small subdivision prior only in development. Square / square root
    // implement T=1/2 and T=2; the middle setting uses the empirical counts.
    bool hot=phase>=2 && variation>=50;
    if(hot){++weights[1];++weights[3];++weights[6];}
    for(int d=1;d<=32;++d){
      int next=step+d;
      if(next>=16) continue;
      if(!on(allowed,next)) weights[d]=0;
      else if(on(skeleton,next)) weights[d]=3*(weights[d]+2);
      else if(d<2) weights[d]=0;
    }
    weights[16-step]+=1;
    int total=0;
    for(int d=1;d<=32;++d){
      unsigned w=weights[d];
      if(!w) continue;
      weights[d]=hot?rootWeight(w):(phase==0 || variation<34?w*w:w);
      total+=weights[d];
    }
    int draw=random(total),gap=1;
    while(draw>=int(weights[gap])) { draw-=weights[gap]; ++gap; }
    const auto& event=source[exemplar];
    int room=gap<16-step?gap:16-step;
    int gate=event.gate?event.gate:4;
    lead_[step]={event.note,event.velocity,uint8_t(gate<4*room?gate:4*room)};
    previousGap_=gap;
    step+=room;
  }
}

void Jam::chainPitches(const MotifNote* source,int count,int phase) {
  int last=-1;
  for(int s=0;s<16;++s) if(lead_[s].velocity) last=s;
  if(last<0) return;
  const auto& chord=jamChord(status_.chord);
  const auto& following=jamChord(nextChord());
  const auto& rule=replies[status_.style];
  const uint16_t tones=replyTones(chord);
  const bool invert=phase==2 && variation>=34;
  const bool close=phase==3 || (status_.automatic && position_==0);
  int pitch=nearestReply(tones,chord.root,lastLead_,59,84);
  bool first=true;
  replyLast_=last;
  for(int step=0;step<=last;++step){
    auto& hit=lead_[step];
    if(!hit.velocity) continue;
    int weights[26]={},total=0;
    for(int n=59;n<=84;++n){
      if(!fitsReply(tones,chord.root,n)) continue;
      const int distance=magnitude(n-pitch);
      if(distance>rule.leap || distance==1 || distance==6 || distance==10 || distance==11) continue;
      int w=distance<=5?3:1;
      for(int i=1;i<count;++i){
        int delta=int(source[i].note)-source[i-1].note;
        int support=4;
        if(intervalDepth_ && i>=2 && int(source[i-1].note)-source[i-2].note==previousInterval_){
          support+=8;
          if(intervalDepth_>=2 && i>=3 && int(source[i-2].note)-source[i-3].note==olderInterval_) support+=16;
        }
        int error=magnitude((n-pitch)-(invert?-delta:delta));
        w+=support/(1+error*error);
      }
      if(distance==0 && count>1) w=(w+1)/2;
      if(!jamScaleTone(status_.style,status_.chord,n,status_.scale)) w=1;
      weights[n-59]=w;total+=w;
    }
    int draw=random(total),chosen=59;
    while(draw>=weights[chosen-59]){draw-=weights[chosen-59];++chosen;}
    if(first && arrivalClass_>=0 && fitsReply(tones,chord.root,arrivalClass_))
      chosen=closestPitch(pitch,arrivalClass_,59,84);
    if(first) arrivalClass_=-1;
    if(step==last && close){
      const int move=(following.root-chord.root+12)%12;
      // V-I: leading tone resolves up. IV-I: the common tonic is held.
      // V-vi: the dominant root rises a whole step to the new minor root.
      int degree=0,arrival=following.root;
      if(move==5 && (tones&(1u<<4))) degree=4;
      else if(move==7 && (tones&(1u<<7))) degree=7;
      else if(move==2 && chord.contains(chord.root+4) && following.contains(following.root+3))
        degree=0;
      else if(following.root!=chord.root && following.root!=(referenceKey(status_)+7)%12){
        for(int d=0;d<12;++d) if((tones&(1u<<d)) && following.contains(chord.root+d)){degree=d;break;}
      }
      chosen=closestPitch(pitch,(chord.root+degree)%12,59,84);
      arrivalClass_=arrival;
    }
    olderInterval_=previousInterval_;previousInterval_=invert?pitch-chosen:chosen-pitch;
    if(intervalDepth_<2) ++intervalDepth_;
    first=false;hit.note=uint8_t(chosen);pitch=chosen;
  }
  lastLead_=pitch;
}

void Jam::voiceReply(int step,JamBeat& beat) const {
  const auto& chord=jamChord(status_.chord);
  const auto& rule=replies[status_.style];
  const uint16_t tones=replyTones(chord);
  auto constrain=[&](JamHit& h){
    if(!h.velocity) return;
    h.note=nearestReply(tones,chord.root,h.note,h.note-6,h.note+6);
    if(h.gate>(16-step)*4) h.gate=(16-step)*4;
  };
  constrain(beat.bass);
  for(auto& h:beat.harmony) constrain(h);
  if(!beat.lead.velocity || (!on(rule.accents,step) && step!=replyLast_)) return;
  for(auto& h:beat.harmony) h={};
  const int top=beat.lead.note;
  int voices=0;uint16_t used=1u<<(top%12);
  for(int d=3;d<=12 && voices<rule.voices;++d){
    if(d!=3 && d!=4 && d!=5 && d!=7 && d!=8 && d!=9 && d!=12) continue;
    if(((status_.style==ChipTune || status_.style==Electro) && d!=12) ||
       (status_.style==AcidHouse && d!=7 && d!=12) ||
       ((status_.style==Rock || status_.style==Miyako || status_.style==ChinesePent) && d<5)) continue;
    int n=top-d;
    if(!fitsReply(tones,chord.root,n) || (d<12 && (used&(1u<<(n%12))))) continue;
    if(d==12 && voices) break;
    used|=1u<<(n%12);
    beat.leadChord[voices++]={uint8_t(n),uint8_t(beat.lead.velocity*3/4),beat.lead.gate};
  }
}
