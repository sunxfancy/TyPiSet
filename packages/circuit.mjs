import {heading} from './i18n.mjs';

const ALIAS = {
  r:'R', resistor:'R', c:'C', capacitor:'C', l:'L', inductor:'L',
  v:'V', vsource:'V', i:'I', isource:'I', d:'D', diode:'D', s:'S', switch:'S',
  pot:'pot', potentiometer:'pot', varistor:'varistor', thermistor:'thermistor',
  photoresistor:'photoR', photor:'photoR', ldr:'photoR', rheostat:'rheostat',
  vres:'vres', vr:'vres', memristor:'memristor', mov:'mov',
  ptc:'thrp', thrp:'thrp', ntc:'thrn', thrn:'thrn',
  piezo:'piezo', piezoelectric:'piezo', cpe:'cpe', fec:'fec',
  thyristor:'thyristor', triac:'triac', solar:'solar',
  nullator:'nullator', norator:'norator',
  inerter:'inerter', reed:'reed', squaremeter:'smeter', smeter:'smeter',
  bandpass:'bandpass', lowpass:'lowpass', highpass:'highpass', bandstop:'bandstop',
  allpass:'allpass', adder:'adder', sacdc:'sacdc', strokediode:'strokediode',
  nmosd:'nmosd', pmosd:'pmosd', cutesw:'cutesw', dinantenna:'dinantenna',
  waves:'waves', tgate:'tgate',
  bnc:'bnc', dynode:'dynode', harmonics:'harmonics', tlinestub:'tlinestub', mslstub:'mslstub',
  wilkinson:'wilkinson', splitter:'splitter', mzm:'mzm', coupler2:'coupler2', fourport:'fourport',
  ganhemt:'ganhemt', 'gan hemt':'ganhemt', isfet:'isfet', lnigbt:'lnigbt',
  instamp:'instamp', 'inst amp':'instamp', fdopamp:'fdopamp', 'fd op amp':'fdopamp',
  nv:'nv', nvsource:'nv', ni:'ni', nisource:'ni', tv:'tv', tvsource:'tv',
  pvsource:'pvsource', qiprobe:'qiprobe', currtap:'currtap',
  afuse:'afuse', squid:'squid', barrier:'barrier', bulb:'bulb', surge:'surge',
  iecconn:'iecconn', proximeter:'proximeter', msport:'msport', msrstub:'msrstub',
  vco:'vco', dipchip:'dipchip', qfpchip:'qfpchip', gmamp:'gmamp',
  photopnp:'photopnp', lpigbt:'lpigbt',
  wfuse:'wfuse', sparkgap:'sparkgap', neon:'neon',
  cpol:'cpol', ecapacitor:'cpol', variablec:'cvar', cvar:'cvar',
  ccute:'ccute', cute:'ccute',
  variablel:'lvar', lvar:'lvar', cuteinductor:'lcute', lcute:'lcute',
  zener:'zener', schottky:'schottky', led:'led', photodiode:'photoD', photod:'photoD',
  tunnel:'tunnel', varicap:'varicap', tvs:'tvs', fulldiode:'fulldiode', fd:'fulldiode',
  laser:'laser', laserd:'laser',
  battery:'battery', battery1:'battery1', battery2:'battery',
  sine:'sine', ac:'sine', square:'square', dc:'V',
  cvsource:'cvsource', cisource:'cisource',
  esource:'esource', gsource:'gsource', hsource:'hsource', fsource:'fsource',
  ammeter:'ammeter', voltmeter:'voltmeter', ohmmeter:'ohmmeter', wattmeter:'wattmeter',
  spring:'spring', damper:'damper', mass:'mass',
  fuse:'fuse', lamp:'lamp', speaker:'speaker', mic:'mic', microphone:'mic',
  buzzer:'buzzer', crystal:'crystal', jumper:'jumper',
  antenna:'antenna', rxantenna:'rxantenna', txantenna:'txantenna', tline:'tline',
  mixer:'mixer', oscillator:'oscillator',
  relay:'relay', motor:'motor', generator:'generator',
  transformer:'transformer', xfmr:'transformer',
  opamp:'opamp', amp:'amp', amplifier:'amp',
  and:'and', or:'or', not:'not', nand:'nand', nor:'nor', xor:'xor', xnor:'xnor', buffer:'buffer',
  dff:'dff', jkff:'jkff', srff:'srff', tff:'tff', latch:'latch',
  mux:'mux', demux:'demux', chip:'chip',
  sevenseg:'sevenseg', display:'sevenseg',
  npn:'npn', pnp:'pnp', nmos:'nmos', pmos:'pmos', njfet:'njfet', pjfet:'pjfet',
  triode:'triode', tetrode:'tetrode', pentode:'pentode', tube:'triode',
  currarrow:'currarrow', voltarrow:'voltarrow', flowarrow:'currarrow',
  terminal:'terminal', term:'terminal', ocirc:'ocirc', circ:'circ',
  diamondpole:'dpole', dpole:'dpole',
  connector:'connector', jack:'connector', plug:'connector',
  block:'block', adc:'adc', dac:'dac', filter:'filter',
  vcc:'vcc', vdd:'vcc', vee:'vee', vss:'vee',
  gnd:'gnd', sgnd:'sgnd', pgnd:'pgnd', cgnd:'cgnd', ngnd:'ngnd', nground:'ngnd',
  short:'short', open:'open', generic:'generic', xgeneric:'xgeneric',
  sgeneric:'sgeneric', tgeneric:'tgeneric', ageneric:'ageneric',
  thermocouple:'thermocouple', oscope:'oscope', oscilloscope:'oscope',
  viscoelastic:'viscoelastic', jack:'jack', plug:'plug',
  nigbt:'nigbt', pigbt:'pigbt', igbt:'nigbt',
  photo:'photo', phototransistor:'photo', npnphoto:'photo',
  nujt:'nujt', pujt:'pujt', ujt:'nujt',
  hemt:'hemt', nigfetebulk:'nigfetebulk', pigfetebulk:'pigfetebulk',
  vacdiode:'vacdiode', tvtube:'vacdiode', nixie:'nixie', magnetron:'magnetron',
  circulator:'circulator', coupler:'coupler', mstline:'mstline', microstrip:'mstline',
  gyrator:'gyrator', rotary:'rotary', schmitt:'schmitt', invschmitt:'invschmitt',
  pvmodule:'pvmodule', voosource:'voosource', ioosource:'ioosource',
  qvprobe:'qvprobe', qpprobe:'qpprobe', iloop:'iloop',
  openbarrier:'openbarrier', wbulb:'wbulb', neonlampcc:'neonlampcc',
  gto:'gto', put:'put', osjumper:'osjumper', csjumper:'csjumper',
  fiber:'fiber', bareantenna:'bareantenna', dsp:'dsp', fft:'fft',
  detector:'detector', saturation:'saturation', sigmoid:'sigmoid',
  phaseshifter:'phaseshifter', sdcdc:'sdcdc', camera:'camera', tvset:'tvset',
  acsymbol:'acsymbol', dcsymbol:'dcsymbol', match:'match',
  ieeeand:'ieeeand', ieeeor:'ieeeor', ngfet:'ngfet', schottkynpn:'schottkynpn',
  dgmos:'dgmos', plainamp:'plainamp', enamp:'enamp',
  sqv:'square', ameter:'ammeter', vmeter:'voltmeter', cogsw:'cutesw',
  oosourcetrans:'oosourcetrans', ooosource:'ooosource', oosourceatrans:'oosourceatrans',
  tlmic:'tlmic', iecplug:'iecplug', iecsocket:'iecsocket',
  sdcac:'sdcac', sacac:'sacac', tacdc:'tacdc',
  piattenuator:'piattenuator', tattenuator:'tattenuator', vpiattenuator:'vpiattenuator',
  biast:'biast', register:'register', bgenerator:'bgenerator', qgenerator:'qgenerator',
  cgenerator:'cgenerator', sinetable:'sinetable', allornothing:'allornothing',
  vphaseshifter:'vphaseshifter', vamp:'vamp',
  barerxantenna:'barerxantenna', baretxantenna:'baretxantenna',
  clockwedge:'clockwedge', photocatode:'photocatode',
  genericsplitter:'genericsplitter', nfet:'nfet', pfet:'pfet', nfetd:'nfetd',
  pfetd:'pfetd', pgfet:'pgfet', tnmosd:'tnmosd', circleinv:'circleinv',
  ieeenand:'ieeenand', ieeenor:'ieeenor', ieeexor:'ieeexor', matube:'matube',
  twoport:'twoport', twoportsplit:'twoportsplit', highpass2:'highpass2',
  lowpass2:'lowpass2', vallpass:'vallpass', ngenerator:'ngenerator',
  vtattenuator:'vtattenuator', tdcac:'tdcac', tacac:'tacac',
  lowpassp:'lowpassp', highpassp:'highpassp', bandpassp:'bandpassp',
  bandstopp:'bandstopp', resonantp:'resonantp', notchp:'notchp',
  trx:'trx', swr:'swr', power:'power', gridnode:'gridnode',
  dcvsource:'dcvsource', diodetube:'diodetube', nullor:'nullor',
  odsjumper:'odsjumper', cdsjumper:'cdsjumper', ldsjumper:'ldsjumper',
  rdsjumper:'rdsjumper', tjumper:'tjumper', nos:'nos', ncs:'ncs',
  spst:'spst', cspst:'cspst', oncs:'oncs', trarrow:'trarrow', tdax:'tdax',
  notcirc:'notcirc', wedgeinv:'wedgeinv', elmech:'elmech',
  phR:'photoR', lasD:'laser', rotaryswitch:'rotary', flipflop:'dff',
  schottkypnp:'schottkypnp', bjtnpn:'bjtnpn', bjtpnp:'bjtpnp',
  nigfete:'nigfete', nigfetd:'nigfetd', pigfetd:'pigfetd',
  muxdemux:'muxdemux', pentodesc:'pentodesc', fdsoi:'fdsoi',
  bodydiode:'bodydiode', bare7seg:'bare7seg',
  singeneric:'singeneric', sresistor:'sresistor', sr:'sresistor',
  scapacitor:'scapacitor', sc:'scapacitor', sinductor:'sinductor', sl:'sinductor',
  choke:'choke', cutechoke:'choke', zzener:'zzener', shockley:'shockley',
  bidiode:'bidiode', bidirectionaldiode:'bidiode',
  gtobar:'gtobar', agtobar:'agtobar', igct:'igct', baertty:'baertty',
  vsourceam:'vsourceam', isourceam:'isourceam', dcisource:'dcisource',
  rmeterwa:'rmeterwa', iloop2:'iloop2', neonlampac:'neonlampac',
  rbuzzer:'rbuzzer', multiwire:'multiwire', vcobox:'vcobox',
  lowpassi:'lowpassi', baretline:'baretline', ncpb:'ncpb', nopbc:'nopbc',
  cncs:'cncs', squarepole:'squarepole', odiamondpole:'odiamondpole',
  osquarepole:'osquarepole', iecplugl:'iecplugl', iecsocketr:'iecsocketr',
  nullatorw:'nullatorw', noratorw:'noratorw', eusurge:'eusurge', amsurge:'amsurge',
  pigfete:'pigfete', circnpn:'circnpn', filamenttube:'filamenttube',
  fdinstamp:'fdinstamp', plainmono:'plainmono', instampra:'instampra',
  ieeenot:'ieeenot', ieeebuffer:'ieeebuffer', ieeexnor:'ieeexnor',
  ieeeschmitt:'ieeeschmitt', ieeetgate:'ieeetgate', alu:'alu',
  bmultiwire:'bmultiwire', tmultiwire:'tmultiwire',
  iecsocketl:'iecsocketl', iecplugr:'iecplugr',
  onos:'onos', cnos:'cnos', ncpbo:'ncpbo', ccsw:'ccsw',
  rmeter:'rmeter', cvsourcesin:'cvsourcesin', cisourcesin:'cisourcesin',
  ecsource:'ecsource', highpassi:'highpassi', bandpassi:'bandpassi',
  inputarrow:'inputarrow',
  cutespdtup:'cutespdtup', cutespdtmid:'cutespdtmid', cutespdtdown:'cutespdtdown',
  ieeeinvschmitt:'ieeeinvschmitt', ieeedtgate:'ieeedtgate',
  gmmono:'gmmono', vfd:'vfd', onebit:'onebit', spdtnode:'spdtnode',
  dotseg:'dotseg', blankport:'blankport', blanknot:'blanknot',
  cosw:'cosw', ccgsw:'ccgsw', cogsw:'cogsw',
  vsourcec:'vsourcec', isourcec:'isourcec',
  cvsourceam:'cvsourceam', cisourceam:'cisourceam',
  sparksgas:'sparksgas',
  cvsourcec:'cvsourcec', cisourcec:'cisourcec',
  sparkcircle:'sparkcircle', lamerican:'lamerican', lvaram:'lvaram',
  iamp:'iamp', tcore:'tcore', dblbipole:'dblbipole', boxinstamp:'boxinstamp',
  jksr:'jksr',
  cutearrowup:'cutearrowup', cutearrowmid:'cutearrowmid', cutearrowdown:'cutearrowdown',
  ccurve:'ccurve', cc:'ccurve',
  fullzener:'fullzener', fullschottky:'fullschottky', fullled:'fullled',
  fullthyristor:'fullthyristor', fulltriac:'fulltriac',
  eugas:'eugas', amgas:'amgas',
  pathnot:'pathnot', pathbuffer:'pathbuffer', pathschmitt:'pathschmitt',
  pathinvschmitt:'pathinvschmitt', pathtgate:'pathtgate', pathdtgate:'pathdtgate',
  capsense:'capsense',
  lvarcute:'lvarcute', lvareu:'lvareu',
  fullzzener:'fullzzener', fulltunnel:'fulltunnel', fullphoto:'fullphoto',
  fullvarcap:'fullvarcap', fulltvs:'fulltvs', fullshockley:'fullshockley', fullbidiode:'fullbidiode',
  fullgto:'fullgto', fullput:'fullput', fulligct:'fulligct',
  fullgtobar:'fullgtobar', fullagtobar:'fullagtobar',
  fulllaser:'fulllaser',
  strokeschottky:'strokeschottky', strokezener:'strokezener', strokezzener:'strokezzener',
  stroketunnel:'stroketunnel', strokephoto:'strokephoto', strokeled:'strokeled',
  strokelaser:'strokelaser', strokevarcap:'strokevarcap', stroketvs:'stroketvs',
  strokethyristor:'strokethyristor', strokeput:'strokeput', strokegto:'strokegto',
  strokegtobar:'strokegtobar', strokeagtobar:'strokeagtobar', strokeigct:'strokeigct'
};

const MULTI = new Set(['npn','pnp','nmos','pmos','njfet','pjfet','nigbt','pigbt','triode','tetrode','pentode',
  'transformer','opamp','amp','and','or','not','nand','nor','xor','xnor','buffer',
  'dff','jkff','srff','tff','latch','mux','demux','chip','sevenseg','relay',
  'photo','nujt','pujt','hemt','nigfetebulk','pigfetebulk','vacdiode','nixie','magnetron',
  'circulator','coupler','gyrator','rotary','schmitt','invschmitt','tgate','nmosd','pmosd',
  'wilkinson','splitter','mzm','coupler2','fourport','ganhemt','isfet','lnigbt','instamp','fdopamp',
  'dipchip','qfpchip','gmamp','photopnp','lpigbt',
  'ieeeand','ieeeor','ngfet','schottkynpn','dgmos','plainamp','enamp',
  'genericsplitter','nfet','pfet','nfetd','pfetd','pgfet','tnmosd','circleinv',
  'ieeenand','ieeenor','ieeexor','matube',
  'schottkypnp','bjtnpn','bjtpnp','nigfete','nigfetd','pigfetd',
  'muxdemux','pentodesc','fdsoi','bodydiode','bare7seg','tjumper',
  'pigfete','circnpn','filamenttube','fdinstamp','plainmono','instampra',
  'ieeenot','ieeebuffer','ieeexnor','ieeeschmitt','ieeetgate','alu',
  'cutespdtup','cutespdtmid','cutespdtdown','ieeeinvschmitt','ieeedtgate',
  'gmmono','vfd','onebit','spdtnode','dotseg','blankport','blanknot',
  'tcore','dblbipole','boxinstamp','jksr',
  'cutearrowup','cutearrowmid','cutearrowdown']);

const GROUND = /^(GND|SGND|PGND|CGND|NGND|TGND|TLGND|RGND|EGND|EGND2)$/i;
const SUPPLY = /^(VCC|VDD|VEE|VSS)$/i;

function fail(msg){ throw Error(msg); }
function clip(v, lo, hi){ return Math.max(lo, Math.min(hi, Math.round(v))); }
function bytes(s){
  let n=0;
  for(const ch of String(s)){
    const c=ch.codePointAt(0);
    n += c<0x80?1:c<0x800?2:c<0x10000?3:4;
  }
  return n;
}

function cleanLabel(s){
  const t=String(s??'').trim();
  if(!t) fail('Expected a non-empty label');
  if(bytes(t)>128) fail('Label exceeds 128 bytes');
  if(/[|$\x00-\x1f]|\[@/.test(t)) fail('Label contains a reserved character');
  return t;
}

function parseAnns(text){
  const ann={label:'', volt:'', curr:''};
  const rest=text.replace(/\b([vil])=([^\s]+)/g, (_,k,v)=>{
    if(k==='l') ann.label=v; else if(k==='v') ann.volt=v; else ann.curr=v;
    return ' ';
  }).replace(/\s+/g,' ').trim();
  return {rest, ann};
}

function parsePart(raw){
  let s=raw.trim();
  let reverse=false, mirror=false;
  if(/^reverse\b/.test(s)){ reverse=true; s=s.slice(7).trim(); }
  if(/^mirror\b/.test(s)){ mirror=true; s=s.slice(6).trim(); }
  if(/^reverse\b/.test(s)) fail('Use reverse once');
  const {rest, ann}=parseAnns(s);
  if(!rest) fail('Expected a component such as R1 10k or pot P1 10k');
  const bits=rest.split(/\s+/);
  let kindTok=bits.shift();
  let id='';
  let kind=ALIAS[kindTok.toLowerCase()];
  if(!kind){
    const named=/^([A-Za-z]+)(\d*)$/.exec(kindTok);
    if(!named) fail('Expected a component such as R1 10k or pot P1 10k');
    kind=ALIAS[named[1].toLowerCase()];
    if(!kind && named[1].length===1) kind=ALIAS[named[1].toLowerCase()];
    id=named[2]||'';
  }
  if(!kind) fail('Unknown component '+kindTok);
  let designator=kindTok;
  if(!id && bits[0] && /^[A-Za-z][A-Za-z0-9]*$/.test(bits[0]) && !ALIAS[bits[0].toLowerCase()] &&
     !/^(open|closed|push|spdt|toggle|at)$/.test(bits[0])){
    designator=bits.shift();
    id=designator.replace(/^[A-Za-z]+/,'')||designator;
  }
  const value=bits.join(' ');
  if(kind==='S' && value && !/^(open|closed|push|spdt|toggle|opening|closing)$/.test(value))
    fail('Switch state is open, closed, push, spdt, toggle, opening or closing');
  if((kind==='S'||kind==='switch') && !value) fail('Switch state is open or closed');
  const shown=ann.label || [designator, value].filter(Boolean).join(' ');
  return {kind, id:designator, value, reverse, mirror,
          label:cleanLabel(shown), volt:ann.volt, curr:ann.curr, multi:MULTI.has(kind)};
}

function looksExtended(body){
  if(/\b(style|size|place|wire|sub|end|bus|cross)\b/.test(body)) return true;
  if(/(?:^|\s)[vil]=/.test(body)) return true;
  if(/\b(pot|varistor|thermistor|photoresistor|photoR|rheostat|cpol|cvar|lvar|lcute|cuteinductor|zener|schottky|led|photodiode|tunnel|varicap|tvs|fulldiode|laser|laserd|battery|battery1|battery2|sine|square|cvsource|cisource|esource|gsource|hsource|fsource|ammeter|voltmeter|ohmmeter|wattmeter|npn|pnp|nmos|pmos|njfet|pjfet|opamp|amp|and|or|nand|nor|xor|xnor|not|buffer|mux|demux|chip|sevenseg|transformer|antenna|rxantenna|txantenna|tline|relay|motor|generator|fuse|lamp|spring|damper|mass|speaker|mic|crystal|terminal|ocirc|connector|diamondpole|dpole|block|adc|dac|filter|mixer|oscillator|dff|jkff|srff|tff|latch|triode|tetrode|pentode|currarrow|voltarrow|jumper)\b/i.test(body))
    return true;
  if(/\b(VCC|VEE|VDD|VSS|SGND|CGND|NGND|PGND|TGND)\b/.test(body)) return true;
  if(/\b(ccute|cute|nground|ngnd|tground|tgnd|tlgnd|rgnd|egnd|egnd2|vres|memristor|mov|ptc|ntc|piezo|cpe|fec|thyristor|triac|solar|nullator|norator|inerter|reed|smeter|bandpass|lowpass|highpass|bandstop|wfuse|sparkgap|neon)\b/i.test(body)) return true;
  if(/\b(short|open|generic|xgeneric|sgeneric|tgeneric|ageneric|thermocouple|oscope|oscilloscope|viscoelastic|jack|plug|nigbt|pigbt|igbt)\b/i.test(body)) return true;
  if(/\b(photo|phototransistor|nujt|pujt|ujt|hemt|nigfetebulk|pigfetebulk|vacdiode|tvtube|nixie|magnetron|circulator|coupler|mstline|microstrip|gyrator|rotary|schmitt|invschmitt)\b/i.test(body)) return true;
  if(/\b(allpass|adder|sacdc|strokediode|nmosd|pmosd|cutesw|dinantenna|waves|tgate)\b/i.test(body)) return true;
  if(/\b(bnc|dynode|harmonics|tlinestub|mslstub|wilkinson|splitter|mzm|coupler2|fourport|ganhemt|isfet|lnigbt|instamp|fdopamp)\b/i.test(body)) return true;
  if(/\b(nv|ni|tv|pvsource|qiprobe|currtap|afuse|squid|barrier|bulb|surge|iecconn|proximeter|msport|msrstub|vco|dipchip|qfpchip|gmamp|photopnp|lpigbt)\b/i.test(body)) return true;
  if(/\b(pvmodule|voosource|ioosource|qvprobe|qpprobe|iloop|openbarrier|wbulb|neonlampcc|gto|put|osjumper|csjumper|fiber|bareantenna|dsp|fft|detector|saturation|sigmoid|phaseshifter|sdcdc|camera|tvset|acsymbol|dcsymbol|match|ieeeand|ieeeor|ngfet|schottkynpn|dgmos|plainamp|enamp)\b/i.test(body)) return true;
  if(/\b(oosourcetrans|ooosource|oosourceatrans|tlmic|iecplug|iecsocket|sdcac|sacac|tacdc|piattenuator|tattenuator|vpiattenuator|biast|register|bgenerator|qgenerator|cgenerator|sinetable|allornothing|vphaseshifter|vamp|barerxantenna|baretxantenna|clockwedge|photocatode|genericsplitter|nfet|pfet|nfetd|pfetd|pgfet|tnmosd|circleinv|ieeenand|ieeenor|ieeexor|matube|sqv|cogsw)\b/i.test(body)) return true;
  if(/\b(twoport|twoportsplit|highpass2|lowpass2|vallpass|ngenerator|vtattenuator|tdcac|tacac|lowpassp|highpassp|bandpassp|bandstopp|resonantp|notchp|trx|swr|power|gridnode|dcvsource|diodetube|nullor|odsjumper|cdsjumper|ldsjumper|rdsjumper|tjumper|nos|ncs|spst|cspst|oncs|trarrow|tdax|notcirc|wedgeinv|elmech|schottkypnp|bjtnpn|bjtpnp|nigfete|nigfetd|pigfetd|muxdemux|pentodesc|fdsoi|bodydiode|bare7seg|rotaryswitch|flipflop)\b/i.test(body)) return true;
  if(/\b(singeneric|sresistor|sr|scapacitor|sc|sinductor|sl|choke|cutechoke|zzener|shockley|bidiode|gtobar|agtobar|igct|baertty|vsourceam|isourceam|dcisource|rmeterwa|iloop2|neonlampac|rbuzzer|multiwire|vcobox|lowpassi|baretline|ncpb|nopbc|cncs|squarepole|odiamondpole|osquarepole|iecplugl|iecsocketr|nullatorw|noratorw|eusurge|amsurge|pigfete|circnpn|filamenttube|fdinstamp|plainmono|instampra|ieeenot|ieeebuffer|ieeexnor|ieeeschmitt|ieeetgate|alu)\b/i.test(body)) return true;
  if(/\b(bmultiwire|tmultiwire|iecsocketl|iecplugr|onos|cnos|ncpbo|ccsw|rmeter|cvsourcesin|cisourcesin|ecsource|highpassi|bandpassi|inputarrow|cutespdtup|cutespdtmid|cutespdtdown|ieeeinvschmitt|ieeedtgate|gmmono|vfd|onebit|spdtnode|dotseg|blankport|blanknot|cosw|ccgsw|cogsw|vsourcec|isourcec|cvsourceam|cisourceam|sparksgas)\b/i.test(body)) return true;
  if(/\b(cvsourcec|cisourcec|sparkcircle|lamerican|lvaram|iamp|tcore|dblbipole|boxinstamp|jksr|cutearrowup|cutearrowmid|cutearrowdown)\b/i.test(body)) return true;
  if(/\b(ccurve|cc|fullzener|fullschottky|fullled|fullthyristor|fulltriac|eugas|amgas|pathnot|pathbuffer|pathschmitt|pathinvschmitt|pathtgate|pathdtgate|capsense)\b/i.test(body)) return true;
  if(/\b(lvarcute|lvareu|fullzzener|fulltunnel|fullphoto|fullvarcap|fulltvs|fullshockley|fullbidiode|fullgto|fullput|fulligct|fullgtobar|fullagtobar)\b/i.test(body)) return true;
  if(/\b(fulllaser|strokeschottky|strokezener|strokezzener|stroketunnel|strokephoto|strokeled|strokelaser|strokevarcap|stroketvs|strokethyristor|strokeput|strokegto|strokegtobar|strokeagtobar|strokeigct)\b/i.test(body)) return true;
  if(/\bS\d*\s+(push|spdt|toggle|opening|closing)\b/.test(body)) return true;
    if(/\b[A-Za-z][A-Za-z0-9]*\.[A-Za-z+-]+\b/.test(body)) return true;
  return false;
}

function legacyParse({title,body,reference,form,locale}, n){
  if(form==='line'){body=title;title='';}
  const rows=body.trim().split(/\n+/).map(s=>s.split('--').map(x=>x.trim()));
  const main=rows.shift(), nets=new Map(), parts=new Set(), d=[];
  function component(s){
    const reverse=/^reverse\s+/.test(s);
    const label=s.replace(/^reverse\s+/,'');
    const m=/^([RCLVDIS]\d*)\s+(.+)$/.exec(label);
    if(!m)throw Error('Expected R1 10k, C1 100nF, L1 1mH, V1 5V, I1 2A, D1 Si or S1 open');
    if(m[1][0]==='S' && !/^(open|closed)$/.test(m[2]))throw Error('Switch state is open or closed');
    if(reverse && !/^[VDI]/.test(m[1]))throw Error('Only V, I and D support reverse');
    if(m[1].length>1&&parts.has(m[1]))throw Error('Duplicate component '+m[1]);
    parts.add(m[1]);
    return {type:m[1][0],label,reverse};
  }
  if(main.length<3||main.length%2!==1)throw Error('Expected IN -- R1 10k -- OUT');
  if(main.at(-1)==='GND'){
    rows.unshift(main.slice(-3));
    main.splice(-2);
  }
  const rail=[];
  main.forEach((v,i)=>{
    if(i%2){rail.at(-1).next=component(v);return;}
    if(!v||nets.has(v)||v==='GND')throw Error('Invalid or duplicate rail node '+v);
    const net={name:v,branches:[]};
    nets.set(v,net);rail.push(net);
  });
  for(const row of rows){
    if(row.length!==3||!nets.has(row[0])||row[2]!=='GND')
      throw Error('Expected rail node -- component -- GND');
    nets.get(row[0]).branches.push(component(row[1]));
  }
  let count=0;
  for(const net of rail){net.slot=count;count+=Math.max(1,net.branches.length);}
  if(count>5)throw Error('Use up to five rail and branch positions');
  const x=i=>count===1?200:Math.round(58+306*i/(count-1)), y=46;
  const line=(...args)=>d.push(['line',...args]);
  function symbol(part,a,b,c,e){
    const vertical=a===c, mid=Math.round(vertical?(b+e)/2:(a+c)/2);
    const point=(p,q)=>vertical?[a+q,mid+p]:[mid+p,b+q];
    const stroke=(p,q,r,s)=>line(...point(p,q),...point(r,s));
    const half={C:3,R:18,L:18,D:9,V:14,I:14,S:12}[part.type];
    const dir=part.reverse?-1:1;
    line(a,b,...point(-half,0));line(...point(half,0),c,e);
    if(part.type==='C'){
      for(const p of [-3,3])stroke(p,-10,p,10);
    }else if(part.type==='D'){
      const cathode=dir*half;
      stroke(-cathode,-10,-cathode,10);
      for(const q of [-10,10])stroke(-cathode,q,cathode,0);
      stroke(cathode,-10,cathode,10);
    }else if(part.type==='S'){
      stroke(-12,0,-5,0);
      stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      d.push(['fill',x0-2,y0-2,x0+2,y0+2],['fill',x1-2,y1-2,x1+2,y1+2]);
      if(part.label.endsWith('closed'))stroke(-5,4,5,4);
      else stroke(-5,0,7,-8);
    }else if(part.type==='I'){
      const ring=[[14,0],[13,5],[10,10],[5,13],[0,14],[-5,13],[-10,10],[-13,5],
                  [-14,0],[-13,-5],[-10,-10],[-5,-13],[0,-14],[5,-13],[10,-10],[13,-5]];
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      stroke(-8*dir,0,6*dir,0);
      stroke(6*dir,0,1*dir,-4);
      stroke(6*dir,0,1*dir,4);
    }else if(part.type==='V'){
      const ring=[[14,0],[13,5],[10,10],[5,13],[0,14],[-5,13],[-10,10],[-13,5],
                  [-14,0],[-13,-5],[-10,-10],[-5,-13],[0,-14],[5,-13],[10,-10],[13,-5]];
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      for(const sign of [1,-1]){
        const [u,v]=point(-6*sign*dir,0);
        line(u-4,v,u+4,v);
        if(sign===1)line(u,v-4,u,v+4);
      }
    }else if(part.type==='R'){
      for(const q of [-5,5])stroke(-18,q,18,q);
      for(const p of [-18,18])stroke(p,-5,p,5);
    }else{
      for(let i=-18;i<18;i+=9){
        stroke(i,0,i+2,-6);stroke(i+2,-6,i+7,-6);stroke(i+7,-6,i+9,0);
      }
    }
    d.push(vertical?['text',a-37,mid,38,part.label]:
                    ['text',mid,b-(part.type==='V'||part.type==='I'?20:17),c-a-4,part.label]);
  }
  rail.forEach((net,i)=>{
    const start=x(net.slot), end=x(net.slot+Math.max(0,net.branches.length-1));
    d.push(['text',start,10,68,net.name]);
    if(end!==start)line(start,y,end,y);
    if(net.next)symbol(net.next,end,y,x(rail[i+1].slot),y);
    net.branches.forEach((part,j)=>{
      const u=x(net.slot+j);
      symbol(part,u,y,u,130);
      for(let k=0;k<3;k++)line(u-11+k*4,130+k*4,u+11-k*4,130+k*4);
      d.push(['fill',u-2,y-2,u+2,y+2]);
    });
    if(!net.branches.length)d.push(['fill',start-2,y-2,start+2,y+2]);
  });
  return [n.heading(heading(locale,reference,title)),n.drawing(400,rows.length?148:64,d)];
}

function extendedParse({title,body,reference,form,locale}, n){
  if(form==='line'){body=title;title='';}
  const lines=body.trim().split(/\n+/).map(s=>s.trim()).filter(Boolean);
  if(!lines.length) fail('Expected a circuit path, place or wire');
  let style='european', size='normal', styleNamed=false;
  const paths=[], places=[], buses=[], crosses=[], subs=[];
  let sub=null;
  function parsePath(line){
    const raw=line.replace(/^wire\s+/,'');
    if(!raw.includes('--')) fail('Expected node -- part -- node, place, bus or cross');
    const segs=raw.split('--').map(s=>s.trim());
    if(segs.length===2){
      if(!segs[0]||!segs[1]||!/^[\w.+-]+$/.test(segs[0])||!/^[\w.+-]+$/.test(segs[1]))
        fail('Expected node -- node for a plain wire');
      return {nodes:segs, parts:[null]};
    }
    if(segs.length<3 || segs.length%2!==1) fail('Expected IN -- R1 10k -- OUT');
    const nodes=[], parts=[];
    for(let i=0;i<segs.length;i++){
      if(i%2===0){
        if(!segs[i] || !/^[\w.+-]+$/.test(segs[i])) fail('Invalid node '+segs[i]);
        nodes.push(segs[i]);
      }else parts.push(parsePart(segs[i]));
    }
    return {nodes, parts};
  }
  for(const line of lines){
    const st=/^style\s+(european|american)$/.exec(line);
    if(st){ style=st[1]; styleNamed=true; continue; }
    const sz=/^size\s+(small|normal|large)$/.exec(line);
    if(sz){ size=sz[1]; continue; }
    const sb=/^sub\s+(.{1,40})$/.exec(line);
    if(sb){
      if(sub) fail('Close the current subcircuit first');
      sub={name:cleanLabel(sb[1]), items:[]};
      continue;
    }
    if(line==='end'){
      if(!sub) fail('end without an open subcircuit');
      subs.push(sub); sub=null; continue;
    }
    const pl=/^place\s+(.+?)\s+at\s+(\d{1,4})(?:\s*,\s*|\s+)(\d{1,4})(?:\s+(.*))?$/.exec(line);
    if(pl){
      const extra=pl[4]||'';
      const part=parsePart(pl[1]);
      const more=parseAnns(extra);
      if(more.ann.label) part.label=cleanLabel(more.ann.label);
      if(more.ann.volt) part.volt=more.ann.volt;
      if(more.ann.curr) part.curr=more.ann.curr;
      if(more.rest) part.value=more.rest;
      if(/\breverse\b/.test(extra)) part.reverse=true;
      if(/\bmirror\b/.test(extra)) part.mirror=true;
      (sub?sub.items:places).push({part, x:+pl[2], y:+pl[3]});
      continue;
    }
    const bu=/^bus\s+(\S+)\s+(\d{1,2})\s+from\s+(\S+)\s+to\s+(\S+)$/.exec(line);
    if(bu){ buses.push({name:cleanLabel(bu[1]), width:+bu[2], from:bu[3], to:bu[4]}); continue; }
    const cr=/^cross(?:\s+(plain|jump))?\s+(\d{1,4})(?:\s*,\s*|\s+)(\d{1,4})$/.exec(line);
    if(cr){ crosses.push({kind:cr[1]||'jump', x:+cr[2], y:+cr[3]}); continue; }
    (sub?sub.items:paths).push(parsePath(line));
  }
  if(sub) fail('Missing end for subcircuit '+sub.name);

  const W=400, scale=size==='small'?0.68:size==='large'?1.38:1;
  const sc=v=>Math.round(v*scale);
  const d=[];
  const push=(op)=>{ if(d.length>=512) fail('Drawing exceeds 512 items'); d.push(op); };
  const X=v=>clip(v,0,W), Y=v=>clip(v,0,2000);
  const upright=[];
  const flat=[];
  const bodies=[];
  const line=(x1,y1,x2,y2)=>{
    if(Math.abs(x1-x2)<2 && Math.abs(y1-y2)>8)
      upright.push({x:(x1+x2)/2, y1:Math.min(y1,y2), y2:Math.max(y1,y2)});
    if(Math.abs(y1-y2)<2 && Math.abs(x1-x2)>8)
      flat.push({y:(y1+y2)/2, x1:Math.min(x1,x2), x2:Math.max(x1,x2)});
    push(['line',X(x1),Y(y1),X(x2),Y(y2)]);
  };
  const text=(x,y,w,s)=>push(['text',X(x),Y(y),Math.max(8,clip(w,8,W)),cleanLabel(s)]);
  const fill=(x1,y1,x2,y2)=>push(['fill',X(Math.min(x1,x2)),Y(Math.min(y1,y2)),X(Math.max(x1,x2)),Y(Math.max(y1,y2))]);
  const box=(x1,y1,x2,y2)=>push(['box',X(Math.min(x1,x2)),Y(Math.min(y1,y2)),X(Math.max(x1,x2)),Y(Math.max(y1,y2))]);
  function wire(x1,y1,x2,y2){
    x1=X(x1); y1=Y(y1); x2=X(x2); y2=Y(y2);
    if(x1===x2 || y1===y2) line(x1,y1,x2,y2);
    else { line(x1,y1,x2,y1); line(x2,y1,x2,y2); }
  }

  const nets=new Map();
  const terminals=[];
  const nodeLabels=[];
  function setNet(name,x,y){
    nets.set(name,{name,x,y});
    return nets.get(name);
  }
  function known(name){ return nets.get(name); }

  const ring=[];
  for(let i=0;i<16;i++){
    const a=i*Math.PI/8;
    ring.push([Math.round(14*scale*Math.cos(a)), Math.round(14*scale*Math.sin(a))]);
  }
  function ringAt(cx, cy, rad){
    const pts=[];
    for(let i=0;i<12;i++){
      const a=i*Math.PI/6;
      pts.push([Math.round(cx+rad*Math.cos(a)), Math.round(cy+rad*Math.sin(a))]);
    }
    for(let i=0;i<pts.length;i++) line(...pts[i], ...pts[(i+1)%pts.length]);
  }

  function pinsFor(kind){
    if(kind==='npn'||kind==='pnp'||kind==='nigbt'||kind==='pigbt'||kind==='photo'||kind==='lnigbt'||kind==='photopnp'||kind==='lpigbt'||kind==='schottkynpn'||kind==='schottkypnp'||kind==='bodydiode') return {b:[-22,0], c:[12,-20], e:[12,20]};
    if(kind==='bjtnpn'||kind==='bjtpnp') return {b:[-22,0], c:[12,-20], c2:[22,-8], e:[12,20]};
    if(kind==='nigfete'||kind==='nigfetd'||kind==='pigfetd'||kind==='fdsoi') return {g:[-22,0], d:[12,-20], s:[12,20], bulk:[24,0]};
    if(kind==='muxdemux') return {a:[-22,-10], b:[-22,10], s:[0,24], y:[22,0]};
    if(kind==='pentodesc') return {g:[-20,10], a:[0,-22], k:[0,22]};
    if(kind==='bare7seg') return {in:[-22,0], out:[22,0]};
    if(kind==='tjumper') return {a:[-22,0], b:[22,0], c:[0,22]};
    if(kind==='pigfete') return {g:[-22,0], d:[12,-20], s:[12,20], bulk:[24,0]};
    if(kind==='circnpn') return {b:[-22,0], c:[12,-20], e:[12,20]};
    if(kind==='filamenttube') return {a:[0,-22], k:[0,22], f1:[-12,22], f2:[12,22]};
    if(kind==='fdinstamp') return {'+':[-22,-10], '-':[-22,10], outp:[22,-8], outm:[22,8]};
    if(kind==='plainmono') return {in:[-22,0], out:[22,0]};
    if(kind==='instampra') return {'+':[-22,-10], '-':[-22,10], out:[22,0], ra1:[0,-22], ra2:[0,22]};
    if(kind==='ieeenot'||kind==='ieeebuffer'||kind==='ieeeschmitt') return {in:[-22,0], out:[22,0]};
    if(kind==='ieeexnor') return {a:[-24,-14], b:[-24,14], y:[22,0]};
    if(kind==='ieeetgate') return {in:[-22,0], out:[22,0], ctl:[0,22]};
    if(kind==='alu') return {a:[-22,-10], b:[-22,10], s:[0,24], y:[22,0]};
    if(kind==='cutespdtup'||kind==='cutespdtmid'||kind==='cutespdtdown'||kind==='spdtnode')
      return {in:[-22,0], o1:[22,-12], o2:[22,12]};
    if(kind==='ieeeinvschmitt') return {in:[-22,0], out:[22,0]};
    if(kind==='ieeedtgate') return {in:[-22,0], out:[22,0], ctl:[0,-22], ctl2:[0,22]};
    if(kind==='gmmono') return {in:[-22,0], out:[22,0]};
    if(kind==='vfd') return {a1:[-12,-22], a2:[0,-22], a3:[12,-22], f1:[-10,22], f2:[10,22]};
    if(kind==='onebit') return {a:[-22,-10], b:[-22,10], cin:[0,22], y:[22,-8], cout:[22,8]};
    if(kind==='dotseg') return {in:[-22,0], out:[22,0]};
    if(kind==='blankport'||kind==='blanknot') return {a:[-22,-8], b:[-22,8], y:[22,0]};
    if(kind==='dgmos') return {g:[-22,-8], g2:[-22,8], d:[12,-20], s:[12,20]};
    if(kind==='nmos'||kind==='pmos'||kind==='nmosd'||kind==='pmosd'||kind==='njfet'||kind==='pjfet'||kind==='hemt'||kind==='ganhemt'||kind==='isfet'||kind==='ngfet'||kind==='nfet'||kind==='pfet'||kind==='nfetd'||kind==='pfetd'||kind==='pgfet'||kind==='tnmosd') return {g:[-22,0], d:[12,-20], s:[12,20]};
    if(kind==='nigfetebulk'||kind==='pigfetebulk') return {g:[-22,0], d:[12,-20], s:[12,20], bulk:[24,0]};
    if(kind==='nujt'||kind==='pujt') return {e:[-22,0], b1:[12,-20], b2:[12,20]};
    if(kind==='triode'||kind==='tetrode'||kind==='pentode') return {g:[-20,10], a:[0,-22], k:[0,22]};
    if(kind==='vacdiode') return {a:[0,-22], k:[0,22]};
    if(kind==='nixie') return {a:[0,-22], k1:[-12,22], k2:[-4,22], k3:[4,22], k4:[12,22]};
    if(kind==='magnetron') return {a:[0,-22], k:[0,22]};
    if(kind==='circulator') return {w:[-22,0], e:[22,0], s:[0,22]};
    if(kind==='coupler'||kind==='coupler2') return {w1:[-22,-10], w2:[-22,10], e1:[22,-10], e2:[22,10]};
    if(kind==='wilkinson'||kind==='splitter'||kind==='genericsplitter') return {in:[-22,0], o1:[22,-12], o2:[22,12]};
    if(kind==='matube') return {a1:[-10,-22], a2:[10,-22], k:[0,22], g:[-22,0]};
    if(kind==='circleinv') return {in:[-22,0], out:[22,0]};
    if(kind==='mzm') return {in:[-22,0], out:[22,0], m:[0,22]};
    if(kind==='fourport') return {w:[-22,0], e:[22,0], n:[0,-22], s:[0,22]};
    if(kind==='gmamp') return {in:[-22,0], out:[22,0]};
    if(kind==='dipchip'||kind==='qfpchip') return {p1:[-24,-8], p2:[-24,8], p3:[24,-8], p4:[24,8]};
    if(kind==='instamp'||kind==='fdopamp'||kind==='opamp'||kind==='amp'){
      if(kind==='fdopamp') return {'+':[-22,-10], '-':[-22,10], outp:[22,-8], outm:[22,8]};
      return {'+':[-22,-10], '-':[-22,10], out:[22,0]};
    }
    if(kind==='gyrator') return {p1:[-22,-12], p2:[-22,12], s1:[22,-12], s2:[22,12]};
    if(kind==='rotary') return {in:[-22,0], o1:[20,-12], o2:[22,0], o3:[20,12]};
    if(kind==='schmitt'||kind==='invschmitt') return {in:[-22,0], out:[22,0]};
    if(kind==='tgate') return {in:[-22,0], out:[22,0], ctl:[0,22]};
    if(kind==='not'||kind==='buffer') return {in:[-22,0], out:[22,0]};
    if(kind==='and'||kind==='nand'||kind==='ieeeand'||kind==='ieeenand') return {a:[-22,-8], b:[-22,8], y:[22,0]};
    if(kind==='or'||kind==='nor'||kind==='xor'||kind==='xnor'||kind==='ieeeor'||kind==='ieeenor'||kind==='ieeexor') return {a:[-24,-14], b:[-24,14], y:[22,0]};
    if(kind==='plainamp'||kind==='enamp') return {'+':[-22,-10], '-':[-22,10], out:[22,0]};
    if(kind==='dff'||kind==='tff'||kind==='latch') return {d:[-22,-8], clk:[-22,8], q:[22,0]};
    if(kind==='jkff'||kind==='srff') return {j:[-22,-10], k:[-22,10], q:[22,0]};
    if(kind==='mux'||kind==='demux') return {a:[-22,-10], b:[-22,10], s:[0,24], y:[22,0]};
    if(kind==='transformer') return {p1:[-22,-12], p2:[-22,12], s1:[22,-12], s2:[22,12]};
    if(kind==='relay') return {coil:[-22,0], a:[22,-10], b:[22,10]};
    if(kind==='chip') return {p1:[-24,-8], p2:[-24,8], p3:[24,-8], p4:[24,8]};
    if(kind==='sevenseg') return {in:[-22,0], out:[22,0]};
    if(kind==='tcore'||kind==='dblbipole') return {p1:[-22,-12], p2:[-22,12], s1:[22,-12], s2:[22,12]};
    if(kind==='boxinstamp') return {'+':[-22,-10], '-':[-22,10], out:[22,0]};
    if(kind==='jksr') return {j:[-22,-10], k:[-22,10], q:[22,0], set:[0,-24], rst:[0,24]};
    if(kind==='cutearrowup'||kind==='cutearrowmid'||kind==='cutearrowdown')
      return {in:[-22,0], o1:[22,-12], o2:[22,12]};
    return {};
  }

  function device(part, x, y){
    const k=part.kind, m=part.mirror?-1:1, r=part.reverse?-1:1;
    const P=(dx,dy)=>[x+dx*m, y+dy*r];
    const S=(a,b,c,e)=>line(...P(a,b),...P(c,e));
    if(k==='npn'||k==='pnp'||k==='nigbt'||k==='pigbt'||k==='photo'||k==='lnigbt'||k==='photopnp'||k==='lpigbt'||k==='schottkynpn'||k==='schottkypnp'||k==='bodydiode'){
      if(k==='nigbt'||k==='pigbt'||k==='lnigbt'||k==='lpigbt'){
        S(-22,0,-14,0); S(-14,-14,-14,14); S(-9,-16,-9,16);
      }else S(-22,0,-8,0);
      if(k==='npn'||k==='pnp'||k==='photo'||k==='photopnp') S(-8,-16,-8,16);
      else S(-9,-16,-9,16);
      const base=k==='nigbt'||k==='pigbt'||k==='lnigbt'||k==='lpigbt'?-9:-8;
      S(base,-8,12,-20); S(base,8,12,20);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='npn'||k==='nigbt'||k==='photo'||k==='lnigbt'){ S(12,20,5,14); S(12,20,10,12); }
      else { S(base,8,base+6,14); S(base,8,base+4,4); }
      if(k==='lnigbt'||k==='lpigbt'){ S(-20,-10,-20,-4); S(-20,-4,-14,-4); }
      if(k==='photo'||k==='photopnp'){ S(-20,-16,-12,-8); S(-20,-16,-16,-16); S(-20,-16,-20,-12); S(-14,-18,-6,-10); S(-14,-18,-10,-18); S(-14,-18,-14,-14); }
      if(k==='schottkynpn'||k==='schottkypnp'){ S(-4,-14,6,-18); S(6,-18,2,-12); S(6,-18,8,-14); S(-2,-16,8,-16); }
      if(k==='bodydiode'){ S(18,-14,18,14); S(18,-8,28,0); S(18,8,28,0); S(28,-8,28,8); S(12,-22,18,-14); S(12,22,18,14); }
    }else if(k==='bjtnpn'||k==='bjtpnp'){
      S(-22,0,-8,0); S(-8,-16,-8,16);
      S(-8,-8,12,-20); S(-8,8,12,20); S(-8,-2,22,-8);
      S(12,-20,12,-28); S(12,20,12,28); S(22,-8,28,-8);
      if(k==='bjtnpn'){ S(12,20,5,14); S(12,20,10,12); }
      else { S(-8,8,-2,14); S(-8,8,-4,4); }
    }else if(k==='nigfete'||k==='nigfetd'||k==='pigfetd'||k==='fdsoi'){
      S(-22,0,-10,0); S(-10,-16,-10,16);
      if(k==='nigfetd'||k==='pigfetd') S(-5,-16,-5,16);
      else { S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16); }
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28); S(-5,0,24,0);
      if(k==='nigfete'||k==='nigfetd'||k==='fdsoi'){ S(2,0,8,-3); S(2,0,8,3); }
      if(k==='pigfetd'){ S(8,0,2,-3); S(8,0,2,3); }
      if(k==='fdsoi'){ S(18,-8,24,0); S(18,8,24,0); }
    }else if(k==='nujt'||k==='pujt'){
      S(-8,-16,-8,16);
      S(-8,-10,12,-20); S(-8,10,12,20);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='nujt'){ S(-22,0,-8,4); S(-8,4,-14,0); S(-8,4,-12,8); }
      else { S(-8,-4,-22,0); S(-14,-2,-8,-4); S(-12,-8,-8,-4); }
    }else if(k==='hemt'||k==='ganhemt'){
      S(-22,0,-8,0); S(-8,-16,-8,16);
      if(k==='ganhemt'){ S(-4,-16,-4,-4); S(-4,4,-4,16); }
      else S(-4,-16,-4,16);
      S(-4,-12,12,-20); S(-4,12,12,20);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='ganhemt'){ S(4,20,10,16); S(4,20,8,22); }
    }else if(k==='isfet'){
      S(-22,0,-10,0); S(-10,-16,-10,16);
      S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16);
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28);
      S(-8,-28,8,-28); S(8,-28,8,-22); S(8,-22,-8,-22); S(-8,-22,-8,-28);
    }else if(k==='nigfetebulk'||k==='pigfetebulk'){
      S(-22,0,-10,0); S(-10,-16,-10,16);
      S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16);
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28); S(-5,0,24,0);
      if(k==='pigfetebulk'){ S(-10,0,-15,-4); S(-10,0,-15,4); }
    }else if(['nmos','pmos','nmosd','pmosd','njfet','pjfet'].includes(k)){
      if(k==='njfet'||k==='pjfet'){
        S(-22,0,-8,0); S(-8,-16,-8,16);
        S(-8,-10,12,-20); S(-8,10,12,20);
      }else{
        S(-22,0,-10,0); S(-10,-16,-10,16);
        if(k==='nmosd'||k==='pmosd') S(-5,-16,-5,16);
        else { S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16); }
        S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      }
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='pmos'||k==='pmosd'){ S(-10,0,-15,-4); S(-10,0,-15,4); }
      if(k==='pjfet'){ S(-8,0,-14,-4); S(-8,0,-14,4); }
    }else if(k==='nfet'||k==='pfet'||k==='nfetd'||k==='pfetd'||k==='pgfet'||k==='tnmosd'){
      S(-22,0,-10,0); S(-10,-16,-10,16);
      if(k==='nfetd'||k==='pfetd'||k==='tnmosd') S(-5,-16,-5,16);
      else { S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16); }
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='nfet'||k==='nfetd'){ S(2,0,8,-3); S(2,0,8,3); }
      if(k==='pfet'||k==='pfetd'||k==='pgfet'){ S(8,0,2,-3); S(8,0,2,3); }
      if(k==='pgfet'){ S(-3,-8,3,-4); S(3,-4,-3,0); S(-3,0,3,4); S(3,4,-3,8); }
      if(k==='tnmosd'){ S(-22,-6,-10,-6); S(-16,-6,-16,6); }
    }else if(k==='ngfet'||k==='dgmos'){
      if(k==='ngfet') S(-22,0,-10,0);
      S(-10,-16,-10,16);
      S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16);
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='ngfet'){ S(-3,-8,3,-4); S(3,-4,-3,0); S(-3,0,3,4); S(3,4,-3,8); }
      if(k==='dgmos'){ S(-22,-8,-10,-8); S(-22,8,-10,8); S(10,0,18,0); S(18,-4,18,4); }
    }else if(k==='triode'||k==='tetrode'||k==='pentode'||k==='pentodesc'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(0,-22,0,-10); S(-10,-10,10,-10); S(-12,8,12,8); S(0,14,0,22);
      if(k==='tetrode') S(-10,-2,10,-2);
      if(k==='pentode'||k==='pentodesc'){ S(-10,-2,10,-2); S(-10,3,10,3); }
      if(k==='pentodesc'){ S(10,3,14,3); S(14,3,14,18); S(14,18,0,18); }
    }else if(k==='vacdiode'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(0,-22,0,-10); S(-10,-10,10,-10); S(-12,8,12,8); S(0,14,0,22);
    }else if(k==='nixie'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(0,-22,0,-10); S(-10,-10,10,-10);
      S(-12,6,-12,14); S(-4,6,-4,14); S(4,6,4,14); S(12,6,12,14);
      S(-12,14,-12,22); S(-4,14,-4,22); S(4,14,4,22); S(12,14,12,22);
    }else if(k==='magnetron'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(0,-22,0,-14); S(0,14,0,22);
      S(-8,-6,-8,6); S(8,-6,8,6); S(-8,0,8,0);
      S(-4,-10,4,-10); S(-4,10,4,10);
    }else if(k==='circulator'){
      for(let i=0;i<12;i++){
        const a=i*Math.PI/6, b=(i+1)*Math.PI/6;
        line(x+Math.round(14*Math.cos(a)), y+Math.round(14*Math.sin(a)),
             x+Math.round(14*Math.cos(b)), y+Math.round(14*Math.sin(b)));
      }
      S(-8,-4,6,-8); S(6,-8,2,-4); S(6,-8,8,-2);
      S(6,6,-2,10); S(-2,10,2,6); S(-2,10,-6,8);
      S(-6,-8,-8,4); S(-8,4,-4,0); S(-8,4,-10,0);
    }else if(k==='coupler'||k==='coupler2'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      if(k==='coupler2'){
        S(-8,-6,-2,-10); S(-2,-10,4,-6); S(4,-6,8,-2);
        S(8,-2,6,2); S(8,-2,4,-1);
        S(8,6,2,10); S(2,10,-4,6); S(-4,6,-8,2);
        S(-8,2,-6,-2); S(-8,2,-4,1);
      }else{
        S(-10,-8,10,8); S(10,8,4,6); S(10,8,8,2);
        S(10,-8,-10,8); S(-10,8,-4,6); S(-10,8,-8,2);
      }
    }else if(k==='wilkinson'||k==='splitter'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(-22,0,-14,0); S(14,-8,22,-12); S(14,8,22,12);
      if(k==='splitter'){
        S(-8,-3,8,-3); S(8,-3,8,3); S(8,3,-8,3); S(-8,3,-8,-3);
        S(2,-10,10,-10); S(10,-10,10,-6); S(10,-6,2,-6); S(2,-6,2,-10);
        S(2,6,10,6); S(10,6,10,10); S(10,10,2,10); S(2,10,2,6);
      }else{
        S(-10,0,0,0); S(0,0,10,-8); S(0,0,10,8);
        S(4,-4,4,4);
      }
    }else if(k==='mzm'){
      S(-16,-12,16,-12); S(16,-12,16,12); S(16,12,-16,12); S(-16,12,-16,-12);
      S(-12,-5,12,-5); S(-12,5,12,5);
      S(-8,0,-4,-3); S(-4,-3,0,0); S(0,0,4,3); S(4,3,8,0);
      S(0,12,0,18);
    }else if(k==='fourport'){
      S(-16,-16,16,-16); S(16,-16,16,16); S(16,16,-16,16); S(-16,16,-16,-16);
      S(-16,0,-8,0); S(8,0,16,0); S(0,-16,0,-8); S(0,8,0,16);
    }else if(k==='instamp'||k==='opamp'||k==='amp'||k==='fdopamp'){
      S(-18,-18,-18,18); S(-18,-18,18,0); S(-18,18,18,0);
      text(x-8,y-8,10,'+'); text(x-8,y+10,10,'-');
      if(k==='instamp'){ S(-14,-6,-10,-2); S(-14,6,-10,2); S(-12,-8,-12,8); }
      if(k==='fdopamp'){ S(10,-6,18,-6); S(10,6,18,6); S(18,-6,22,-8); S(18,6,22,8); }
    }else if(k==='gyrator'){
      ringAt(x-7, y, 8); ringAt(x+7, y, 8);
      S(-22,-12,-14,-12); S(-22,12,-14,12); S(14,-12,22,-12); S(14,12,22,12);
    }else if(k==='rotary'){
      for(let i=0;i<12;i++){
        const a=i*Math.PI/6, b=(i+1)*Math.PI/6;
        line(x+Math.round(12*Math.cos(a)), y+Math.round(12*Math.sin(a)),
             x+Math.round(12*Math.cos(b)), y+Math.round(12*Math.sin(b)));
      }
      S(-22,0,-12,0); S(0,0,14,-10);
      S(16,-12,20,-12); S(18,0,22,0); S(16,12,20,12);
      fill(x+14, y-14, x+18, y-10); fill(x+16, y-2, x+20, y+2); fill(x+14, y+10, x+18, y+14);
    }else if(k==='schmitt'||k==='invschmitt'){
      S(-14,-12,-14,12); S(-14,-12,12,0); S(-14,12,12,0);
      S(-8,4,-4,4); S(-4,4,-4,-4); S(-4,-4,2,-4); S(2,-4,2,4); S(2,4,6,4);
      if(k==='invschmitt') fill(...P(15,-3), ...P(21,3));
    }else if(k==='tgate'){
      S(-16,-12,-16,12); S(-16,-12,0,0); S(-16,12,0,0);
      S(16,-12,16,12); S(16,-12,0,0); S(16,12,0,0);
      S(0,0,0,16);
    }else if(styleNamed && style==='european' && ['and','nand','or','nor','xor','xnor','not','buffer'].includes(k)){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      const mark=k==='and'||k==='nand'?'&':k==='or'||k==='nor'?'>=1':k==='xor'||k==='xnor'?'=1':'1';
      text(x, y, 28, mark);
      if(k==='nand'||k==='nor'||k==='xnor'||k==='not') fill(...P(17,-3), ...P(23,3));
    }else if(['and','nand','or','nor','xor','xnor','not','buffer'].includes(k)){
      if(k==='and'||k==='nand'){
        S(-16,-14,-16,14); S(-16,-14,-2,-14); S(-16,14,-2,14);
        S(-2,-14,8,-10); S(8,-10,14,0); S(14,0,8,10); S(8,10,-2,14);
      }else if(k==='not'||k==='buffer'){
        S(-14,-12,-14,12); S(-14,-12,12,0); S(-14,12,12,0);
      }else{
        S(-16,-14,-8,0); S(-16,14,-8,0);
        S(-16,-14,6,-10); S(6,-10,14,0); S(14,0,6,10); S(6,10,-16,14);
        if(k==='xor'||k==='xnor'){ S(-20,-14,-12,0); S(-20,14,-12,0); }
      }
      if(k==='nand'||k==='nor'||k==='xnor'||k==='not') fill(...P(15,-3), ...P(21,3));
    }else if(['dff','jkff','srff','tff','latch'].includes(k)){
      box(x-16,y-18,x+16,y+18);
      text(x-6,y-8,16, k==='jkff'?'J':k==='srff'?'S':k==='tff'?'T':'D');
      text(x+8,y,12,'Q');
      S(-16,8,-10,8); S(-10,8,-13,4); S(-10,8,-13,12);
      S(-22,-8,-16,-8); S(-22,8,-16,8); S(16,0,22,0);
    }else if(k==='mux'||k==='demux'||k==='muxdemux'){
      S(-14,-16,-14,16); S(-14,-16,12,-8); S(-14,16,12,8); S(12,-8,12,8);
      text(x-1,y,22,k==='mux'?'MUX':k==='demux'?'DMX':'M/D');
      if(k==='muxdemux'){ S(0,16,0,24); S(-16,0,-8,0); S(8,0,16,0); }
    }else if(k==='transformer'){
      for(let i=-12;i<=6;i+=6){ S(-10,i,-10,i+3); S(-10,i+3,-3,i+3); S(-3,i+3,-3,i+6); }
      for(let i=-12;i<=6;i+=6){ S(10,i,10,i+3); S(10,i+3,3,i+3); S(3,i+3,3,i+6); }
      S(-1,-16,-1,16); S(1,-16,1,16);
      S(-22,-12,-10,-12); S(-22,12,-10,12); S(10,-12,22,-12); S(10,12,22,12);
    }else if(k==='relay'){
      box(x-16,y-8,x-2,y+8); S(6,-10,18,-10); S(6,10,18,10); S(6,-10,16,6);
    }else if(k==='chip'||k==='dipchip'||k==='qfpchip'){
      box(x-18,y-16,x+18,y+16); text(x,y,32, part.value||part.id||'IC');
      S(-24,-8,-18,-8); S(-24,8,-18,8); S(18,-8,24,-8); S(18,8,24,8);
      if(k==='chip'){
        fill(x-15,y-13,x-11,y-9);
        text(x-28,y-16,10,'1'); text(x-28,y+16,10,'2');
        text(x+28,y-16,10,'3'); text(x+28,y+16,10,'4');
      }
      if(k==='dipchip'){ S(-6,-16,6,-16); S(-6,-16,-6,-12); S(6,-16,6,-12); }
      if(k==='qfpchip'){
        S(-8,-20,-8,-16); S(8,-20,8,-16); S(-8,16,-8,20); S(8,16,8,20);
        S(-22,-4,-18,-4); S(-22,4,-18,4); S(18,-4,22,-4); S(18,4,22,4);
      }
    }else if(k==='gmamp'){
      S(-16,-14,-16,14); S(-16,-14,16,0); S(-16,14,16,0);
      S(-4,-5,0,0); S(0,0,-4,5); S(-4,5,-8,0); S(-8,0,-4,-5);
    }else if(k==='plainamp'){
      S(-16,-16,-16,16); S(-16,-16,16,0); S(-16,16,16,0);
    }else if(k==='enamp'){
      S(-16,-16,16,-16); S(16,-16,16,16); S(16,16,-16,16); S(-16,16,-16,-16);
      text(x-8,y-7,10,'+'); text(x-8,y+7,10,'-');
    }else if(k==='ieeeand'||k==='ieeeor'||k==='ieeenand'||k==='ieeenor'||k==='ieeexor'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      text(x, y, 28, k==='ieeeand'||k==='ieeenand'?'&':k==='ieeexor'?'=1':'>=1');
      if(k==='ieeenand'||k==='ieeenor') fill(...P(17,-3), ...P(23,3));
    }else if(k==='circleinv'){
      S(-14,-12,-14,12); S(-14,-12,12,0); S(-14,12,12,0);
      ringAt(...P(16,0), 4);
    }else if(k==='genericsplitter'){
      S(-16,-14,-16,14); S(-16,-14,16,0); S(-16,14,16,0);
      S(-22,0,-16,0); S(16,0,22,-12); S(16,0,22,12);
    }else if(k==='matube'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(-10,-22,-10,-8); S(10,-22,10,-8);
      S(-12,-8,12,-8); S(-10,0,10,0); S(-8,8,8,8); S(0,14,0,22);
      S(-22,0,-12,0);
    }else if(k==='bare7seg'){
      box(x-14,y-22,x+14,y+22);
      S(-8,-16,8,-16); S(8,-15,8,-1); S(8,1,8,15); S(-8,16,8,16);
      S(-8,1,-8,15); S(-8,-15,-8,-1); S(-8,0,8,0);
    }else if(k==='tjumper'){
      S(-22,0,-8,0); S(8,0,22,0); S(0,8,0,22);
      ringAt(...P(-8,0), 3); ringAt(...P(8,0), 3); ringAt(...P(0,8), 3);
      S(-5,0,5,-8);
    }else if(k==='pigfete'){
      S(-22,0,-10,0); S(-10,-16,-10,16);
      S(-5,-16,-5,-9); S(-5,-3,-5,3); S(-5,9,-5,16);
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28); S(-5,0,24,0);
      S(8,0,2,-3); S(8,0,2,3);
    }else if(k==='circnpn'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(-22,0,-8,0); S(-8,-12,-8,12);
      S(-8,-6,10,-14); S(-8,6,10,14);
      S(10,-14,10,-22); S(10,14,10,22);
      S(10,14,4,10); S(10,14,8,8);
    }else if(k==='filamenttube'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(0,-22,0,-10); S(-10,-10,10,-10); S(-10,6,10,6); S(0,6,0,14);
      S(-8,14,-4,18); S(-4,18,0,14); S(0,14,4,18); S(4,18,8,14);
      S(-12,22,-8,14); S(12,22,8,14);
    }else if(k==='fdinstamp'||k==='instampra'){
      S(-18,-18,-18,18); S(-18,-18,18,0); S(-18,18,18,0);
      text(x-8,y-8,10,'+'); text(x-8,y+10,10,'-');
      S(-14,-6,-10,-2); S(-14,6,-10,2); S(-12,-8,-12,8);
      if(k==='fdinstamp'){ S(10,-6,18,-6); S(10,6,18,6); }
      if(k==='instampra'){ S(0,-12,0,-22); S(0,12,0,22); }
    }else if(k==='plainmono'){
      S(-16,-16,-16,16); S(-16,-16,16,0); S(-16,16,16,0);
      S(-22,0,-16,0);
    }else if(k==='ieeenot'||k==='ieeebuffer'||k==='ieeexnor'||k==='ieeeschmitt'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      text(x, y, 28, k==='ieeexnor'?'=1':'1');
      if(k==='ieeeschmitt'){ S(-6,6,-2,6); S(-2,6,-2,-2); S(-2,-2,4,-2); S(4,-2,4,6); S(4,6,8,6); }
      if(k==='ieeenot'||k==='ieeexnor') fill(...P(17,-3), ...P(23,3));
    }else if(k==='ieeetgate'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      text(x, y, 28, 'TG');
      S(0,14,0,22);
    }else if(k==='alu'){
      S(-16,-18,-16,18); S(-16,-18,14,-10); S(-16,18,14,10); S(14,-10,14,10);
      text(x-1,y,22,'ALU');
      S(0,18,0,24); S(-22,-10,-16,-10); S(-22,10,-16,10); S(14,0,22,0);
    }else if(k==='cutespdtup'||k==='cutespdtmid'||k==='cutespdtdown'||k==='spdtnode'||
             k==='cutearrowup'||k==='cutearrowmid'||k==='cutearrowdown'){
      S(-22,0,-10,0);
      if(k==='spdtnode'){
        S(-10,-4,-10,4); S(10,-12,22,-12); S(10,12,22,12);
        S(-10,0,10,-12);
      }else{
        const diamond=(cx,cy)=>{ S(cx-4,cy,cx,cy-4); S(cx,cy-4,cx+4,cy); S(cx+4,cy,cx,cy+4); S(cx,cy+4,cx-4,cy); };
        diamond(-8,0); diamond(8,-12); diamond(8,12);
        S(8,-12,22,-12); S(8,12,22,12);
        const arrow=k.startsWith('cutearrow');
        const up=k==='cutespdtup'||k==='cutearrowup';
        const down=k==='cutespdtdown'||k==='cutearrowdown';
        if(up){ S(-4,0,6,-10); if(arrow){ S(6,-10,1,-8); S(6,-10,4,-5); } }
        else if(down){ S(-4,0,6,10); if(arrow){ S(6,10,1,8); S(6,10,4,5); } }
        else { S(-4,0,8,0); if(arrow){ S(8,0,4,-3); S(8,0,4,3); } }
      }
    }else if(k==='tcore'){
      S(-22,-12,-8,-12); S(-22,12,-8,12); S(8,-12,22,-12); S(8,12,22,12);
      S(-4,-16,-4,16); S(4,-16,4,16);
    }else if(k==='dblbipole'){
      S(-16,-16,16,-16); S(16,-16,16,-2); S(16,-2,-16,-2); S(-16,-2,-16,-16);
      S(-16,2,16,2); S(16,2,16,16); S(16,16,-16,16); S(-16,16,-16,2);
      S(-22,-12,-16,-12); S(-22,12,-16,12); S(16,-12,22,-12); S(16,12,22,12);
      text(x, y-9, 18, 'A');
      text(x, y+9, 18, 'v');
    }else if(k==='boxinstamp'){
      S(-20,-18,20,-18); S(20,-18,20,18); S(20,18,-20,18); S(-20,18,-20,-18);
      S(-14,-12,-14,12); S(-14,-12,12,0); S(-14,12,12,0);
      text(x-8,y-6,10,'+'); text(x-8,y+8,10,'-');
      S(-11,-4,-8,-1); S(-11,4,-8,1); S(-9,-6,-9,6);
      S(-22,-10,-20,-10); S(-22,10,-20,10); S(20,0,22,0);
    }else if(k==='jksr'){
      box(x-16,y-18,x+16,y+18);
      text(x-6,y-8,16,'J');
      text(x+8,y,12,'Q');
      text(x,y-12,12,'S');
      text(x,y+12,12,'R');
      S(-16,8,-10,8); S(-10,8,-13,4); S(-10,8,-13,12);
      S(-22,-8,-16,-8); S(-22,8,-16,8); S(16,0,22,0);
      S(0,-24,0,-18); S(0,18,0,24);
    }else if(k==='ieeeinvschmitt'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      S(-6,6,-2,6); S(-2,6,-2,-2); S(-2,-2,4,-2); S(4,-2,4,6); S(4,6,8,6);
      fill(...P(17,-3), ...P(23,3));
    }else if(k==='ieeedtgate'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      text(x, y, 28, 'TG');
      S(0,-14,0,-22); S(0,14,0,22);
    }else if(k==='gmmono'){
      S(-16,-14,-16,14); S(-16,-14,16,0); S(-16,14,16,0);
      S(-4,-5,0,0); S(0,0,-4,5); S(-4,5,-8,0); S(-8,0,-4,-5);
      S(-22,0,-16,0);
    }else if(k==='vfd'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(-12,-22,-12,-10); S(0,-22,0,-10); S(12,-22,12,-10);
      S(-12,-10,12,-10);
      S(-8,12,-4,16); S(-4,16,0,12); S(0,12,4,16); S(4,16,8,12);
      S(-10,22,-8,12); S(10,22,8,12);
    }else if(k==='onebit'){
      box(x-16,y-18,x+16,y+18);
      S(-7,0,7,0); S(0,-7,0,7);
      S(0,18,0,22); S(16,-8,22,-8); S(16,8,22,8);
      S(-22,-10,-16,-10); S(-22,10,-16,10);
    }else if(k==='dotseg'){
      box(x-14,y-22,x+16,y+22);
      S(-8,-16,8,-16); S(8,-15,8,-1); S(8,1,8,15); S(-8,16,8,16);
      S(-8,1,-8,15); S(-8,-15,-8,-1); S(-8,0,8,0);
      fill(x+10,y+16,x+13,y+19);
    }else if(k==='blankport'||k==='blanknot'){
      S(-16,-14,16,-14); S(16,-14,16,14); S(16,14,-16,14); S(-16,14,-16,-14);
      if(k==='blanknot') fill(...P(17,-3), ...P(23,3));
    }else if(k==='sevenseg'){
      const digit=String(part.value||'8');
      const on={
        '0':'abcdef','1':'bc','2':'abged','3':'abgcd','4':'fgbc','5':'afgcd',
        '6':'afgedc','7':'abc','8':'abcdefg','9':'abcfgd',
        A:'abcefg', B:'cdefg', C:'adef', D:'bcdeg', E:'adefg', F:'aefg',
        a:'abcefg', b:'cdefg', c:'deg', d:'bcdeg', e:'adefg', f:'aefg'
      }[digit]||'abcdefg';
      box(x-14,y-22,x+14,y+22);
      const seg={
        a:[x-8,y-16,x+8,y-16], b:[x+8,y-15,x+8,y-1], c:[x+8,y+1,x+8,y+15],
        d:[x-8,y+16,x+8,y+16], e:[x-8,y+1,x-8,y+15], f:[x-8,y-15,x-8,y-1],
        g:[x-8,y,x+8,y]
      };
      for(const [name,pts] of Object.entries(seg)){
        if(!on.includes(name)) continue;
        line(...pts);
        if(name==='a'||name==='d'||name==='g') line(pts[0],pts[1]+1,pts[2],pts[3]+1);
        else line(pts[0]+1,pts[1],pts[2]+1,pts[3]);
      }
    }else{
      bipole(part, x-sc(28), y, x+sc(28), y);
      return;
    }
    const pins=pinsFor(k);
    const below=Object.values(pins).some(off=>off[1]>=16 && Math.abs(off[0])<8);
    if(k==='mux'||k==='demux'||k==='muxdemux') text(x, Math.max(12, y-44), 52, part.label);
    else if(k==='triode'||k==='tetrode'||k==='pentode'||k==='pentodesc'||k==='vacdiode'||k==='nixie'||k==='magnetron') text(x+42, Math.max(12, y-30), 36, part.label);
    else if(k==='nigbt'||k==='pigbt'||k==='lnigbt'||k==='lpigbt'||k==='photopnp') text(x-36, Math.max(12, y-40), 36, part.label);
    else if(k==='photo'||k==='nujt'||k==='pujt'||k==='hemt'||k==='ganhemt'||k==='isfet'||k==='nigfetebulk'||k==='pigfetebulk'||k==='nmosd'||k==='pmosd'||k==='ngfet'||k==='dgmos'||k==='schottkynpn'||k==='schottkypnp'||k==='bjtnpn'||k==='bjtpnp'||k==='nigfete'||k==='nigfetd'||k==='pigfetd'||k==='fdsoi'||k==='bodydiode'||k==='nfet'||k==='pfet'||k==='nfetd'||k==='pfetd'||k==='pgfet'||k==='tnmosd'||k==='pigfete'||k==='circnpn') text(x-36, Math.max(12, y-40), 36, part.label);
    else if(k==='fourport') text(x+48, y-28, 40, part.label);
    else if(k==='circulator'||k==='coupler'||k==='coupler2'||k==='gyrator'||k==='rotary'||k==='tgate'||k==='wilkinson'||k==='splitter'||k==='mzm'||k==='genericsplitter'||k==='matube') text(x, Math.max(12, y-36), 48, part.label);
    else if(k==='instamp'||k==='fdopamp'||k==='plainamp'||k==='enamp'||k==='fdinstamp'||k==='plainmono'||k==='instampra') text(x, Math.max(12, y-40), 48, part.label);
    else if(k==='filamenttube') text(x+42, Math.max(12, y-30), 36, part.label);
    else if(k==='alu'||k==='ieeetgate'||k==='ieeedtgate'||k==='onebit'||k==='cutespdtup'||k==='cutespdtmid'||k==='cutespdtdown'||k==='spdtnode') text(x, Math.max(12, y-40), 48, part.label);
    else if(k==='cutearrowup'||k==='cutearrowmid'||k==='cutearrowdown') text(Math.min(360, x+40), Math.max(12, y-22), 40, part.label);
    else if(k==='tcore'||k==='dblbipole'||k==='boxinstamp') text(x, Math.max(12, y-44), 48, part.label);
    else if(k==='jksr') text(Math.max(28, x-36), Math.max(12, y-32), 44, part.label);
    else if(k==='vfd') text(x+48, y+8, 36, part.label);
    else if(k==='gmmono'||k==='ieeeinvschmitt'||k==='blankport'||k==='blanknot') text(x, Math.max(12, y-40), 48, part.label);
    else if(below) text(x, Math.max(12, y-36), 52, part.label);
    else text(x, y+(k==='sevenseg'?36:34), 52, part.label);
    bodies.push({x1:x-26, y1:y-26, x2:x+26, y2:y+26, lx:x, ly:k==='mux'||k==='demux'?y-44:y+34, lw:40});
    part.pins={};
    for(const [name,off] of Object.entries(pins)){
      const [px,py]=P(off[0],off[1]);
      part.pins[name]={x:px,y:py};
      setNet((part.id||part.label)+'.'+name, px, py);
      const [ax,ay]=attachPoint(k, off[0], off[1], m, r);
      line(px, py, x+ax, y+ay);
    }
  }

  function attachPoint(kind, dx, dy, m, r){
    const sx=dx<0?-1:dx>0?1:0, sy=dy<0?-1:dy>0?1:0;
    if(styleNamed && style==='european' && ['and','nand','or','nor','xor','xnor','not','buffer'].includes(kind))
      return [sx*16*m, dy*r];
    if(kind==='and'||kind==='nand') return [sx*(dx<0?16:14)*m, dy*r];
    if(kind==='or'||kind==='nor') return [sx*16*m, dy*r];
    if(kind==='xor'||kind==='xnor') return [sx*20*m, dy*r];
    if(kind==='mux'||kind==='demux'){
      if(dy>0) return [0, 12*r];
      return [sx*14*m, dy*r];
    }
    if(kind==='sevenseg'||kind==='bare7seg') return [sx*14*m, 0];
    if(kind==='tjumper') return dy>0 ? [0, 8*r] : [sx*8*m, 0];
    if(kind==='muxdemux'){
      if(dy>0) return [0, 16*r];
      return [sx*14*m, dy*r];
    }
    if(kind==='chip'||kind==='dipchip'||kind==='qfpchip') return [sx*18*m, dy*r];
    if(kind==='gmamp'||kind==='plainamp') return [sx*16*m, 0];
    if(kind==='enamp'||kind==='ieeeand'||kind==='ieeeor'||kind==='ieeenand'||kind==='ieeenor'||kind==='ieeexor'||kind==='ieeenot'||kind==='ieeebuffer'||kind==='ieeexnor'||kind==='ieeeschmitt') return [sx*16*m, dy*r];
    if(kind==='ngfet'||kind==='dgmos'||kind==='schottkynpn'||kind==='schottkypnp'||kind==='bjtnpn'||kind==='bjtpnp'||kind==='nigfete'||kind==='nigfetd'||kind==='pigfetd'||kind==='fdsoi'||kind==='bodydiode'||kind==='nfet'||kind==='pfet'||kind==='nfetd'||kind==='pfetd'||kind==='pgfet'||kind==='tnmosd'||kind==='pigfete'||kind==='circnpn') return [sx*12*m, dy*r];
    if(['dff','jkff','srff','tff','latch'].includes(kind)) return [sx*16*m, dy*r];
    if(kind==='opamp'||kind==='amp'||kind==='instamp'||kind==='instampra') return [sx*18*m, dy*r];
    if(kind==='fdopamp'||kind==='fdinstamp') return dx<0 ? [sx*18*m, dy*r] : [18*m, dy*r];
    if(kind==='plainmono') return [sx*16*m, 0];
    if(kind==='filamenttube') return dy<0 ? [0, -14*r] : [dx*m, 14*r];
    if(kind==='ieeetgate') return dy>0 ? [0, 14*r] : [sx*16*m, 0];
    if(kind==='alu'){
      if(dy>0) return [0, 18*r];
      return [sx*16*m, dy*r];
    }
    if(kind==='cutespdtup'||kind==='cutespdtmid'||kind==='cutespdtdown'||kind==='spdtnode')
      return dx<0 ? [-10*m, 0] : [10*m, dy*r];
    if(kind==='ieeeinvschmitt'||kind==='blankport'||kind==='blanknot') return [sx*16*m, dy*r];
    if(kind==='ieeedtgate') return dy ? [0, sy*14*r] : [sx*16*m, 0];
    if(kind==='gmmono') return [sx*16*m, 0];
    if(kind==='vfd') return dy<0 ? [dx*m, -14*r] : [dx*m, 14*r];
    if(kind==='onebit'){
      if(dy>0 && Math.abs(dx)<2) return [0, 18*r];
      return [sx*16*m, dy*r];
    }
    if(kind==='tcore'||kind==='dblbipole') return [sx*16*m, dy*r];
    if(kind==='boxinstamp') return [sx*18*m, dy*r];
    if(kind==='jksr'){
      if(Math.abs(dy)>Math.abs(dx)) return [0, sy*18*r];
      return [sx*16*m, dy*r];
    }
    if(kind==='cutearrowup'||kind==='cutearrowmid'||kind==='cutearrowdown')
      return dx<0 ? [-10*m, 0] : [10*m, dy*r];
    if(kind==='dotseg') return [sx*16*m, 0];
    if(kind==='instampra' && Math.abs(dy)>Math.abs(dx)) return [0, sy*18*r];
    if(kind==='wilkinson'||kind==='splitter'||kind==='genericsplitter') return dx<0 ? [-14*m, 0] : [14*m, dy*r];
    if(kind==='circleinv') return [sx*16*m, 0];
    if(kind==='matube') return [dx*m, dy*r];
    if(kind==='mzm') return dy>0 ? [0, 12*r] : [sx*16*m, 0];
    if(kind==='fourport') return [sx*16*m, sy*16*r];
    if(kind==='coupler2') return [sx*16*m, dy*r];
    if(kind==='not'||kind==='buffer'||kind==='schmitt'||kind==='invschmitt') return [sx*14*m, 0];
    if(kind==='tgate') return dy>0 ? [0, 16*r] : [sx*16*m, 0];
    if(kind==='vacdiode'||kind==='magnetron') return [0, (dy<0?-14:14)*r];
    if(kind==='nixie') return dy<0 ? [0, -14*r] : [dx*m, 14*r];
    if(kind==='circulator') return [Math.round(sx*14*m), Math.round(sy*14*r)];
    if(kind==='coupler'||kind==='gyrator') return [sx*16*m, dy*r];
    if(kind==='rotary') return [dx*m, dy*r];
    if(Math.abs(dx)>=Math.abs(dy)) return [(dx<0?dx+8:dx-8)*m, dy*r];
    return [dx*m, (dy<0?dy+8:dy-8)*r];
  }

  function bipole(part, a, b, c, e){
    if(!part){ wire(a,b,c,e); return; }
    if(part.multi){
      const mx=Math.round((a+c)/2), my=Math.round((b+e)/2);
      device(part, mx, my);
      wire(a,b,mx,my); wire(mx,my,c,e);
      return;
    }
    const vertical=Math.abs(a-c)<2;
    if(!vertical && Math.abs(b-e)>=2){
      wire(a,b,c,e);
      return;
    }
    const mid=Math.round(vertical?(b+e)/2:(a+c)/2);
    const along=part.reverse?-1:1, across=part.mirror?-1:1;
    const point=(p,q)=>{
      p=sc(p); q=sc(q);
      return vertical?[a+q*across, mid+p*along]:[mid+p*along, b+q*across];
    };
    const stroke=(p,q,r,s)=>line(...point(p,q),...point(r,s));
    const hub=()=>point(0,0);
    const ringStroke=()=>ring.forEach((p,i)=>line(hub()[0]+p[0], hub()[1]+p[1],
      hub()[0]+ring[(i+1)%ring.length][0], hub()[1]+ring[(i+1)%ring.length][1]));
    const k=part.kind;
    let leadL=16, leadR=16;
    if(k==='C'||k==='cvar'||k==='ccute'){ leadL=3; leadR=3; }
    else if(k==='ccurve'){ leadL=4; leadR=8; }
    else if(k==='capsense'){ leadL=4; leadR=4; }
    else if(k==='piezo'||k==='cpe'||k==='fec'){ leadL=8; leadR=8; }
    else if(k==='lcute'||k==='lvarcute'||k==='lvareu'){ leadL=16; leadR=16; }
    else if(k==='cpol'){ leadL=3; leadR=11; }
    else if(['D','zener','schottky','led','photoD','tvs','fulldiode','laser','fullzener','fullschottky','fullled'].includes(k)){ leadL=10; leadR=10; }
    else if(k==='pathnot'){ leadL=14; leadR=17; }
    else if(k==='pathbuffer'){ leadL=14; leadR=10; }
    else if(k==='pathschmitt'){ leadL=16; leadR=14; }
    else if(k==='pathinvschmitt'){ leadL=16; leadR=20; }
    else if(k==='pathtgate'){ leadL=16; leadR=16; }
    else if(k==='pathdtgate'){ leadL=28; leadR=28; }
    else if(k==='eugas'||k==='amgas'||k==='fullthyristor'||k==='fulltriac'||k==='fullgto'||k==='fullput'){ leadL=14; leadR=12; }
    else if(k==='fulltunnel'||k==='stroketunnel'){ leadL=13; leadR=10; }
    else if(['fullzzener','fullphoto','fullvarcap','fulltvs','fullshockley','fullbidiode','fulligct','fullgtobar','fullagtobar','fulllaser','strokeschottky','strokezener','strokezzener','strokephoto','strokeled','strokelaser','strokevarcap','stroketvs','strokethyristor','strokeput','strokegto','strokegtobar','strokeagtobar','strokeigct'].includes(k)){ leadL=12; leadR=12; }
    else if(k==='varicap'){ leadL=10; leadR=12; }
    else if(k==='tunnel'){ leadL=13; leadR=10; }
    else if(k==='S'||k==='switch'){ leadL=12; leadR=12; }
    else if(['V','I','sine','square','cvsource','cisource','esource','gsource','hsource','fsource','ammeter','voltmeter','ohmmeter','wattmeter','lamp','motor','generator','mic'].includes(k)){ leadL=14; leadR=14; }
    else if(k==='fuse'){ leadL=14; leadR=14; }
    else if(k==='crystal'){ leadL=11; leadR=11; }
    else if(k==='mass'){ leadL=12; leadR=12; }
    else if(k==='speaker'||k==='buzzer'){ leadL=10; leadR=9; }
    else if(k==='terminal'){ leadL=5; leadR=5; }
    else if(k==='ocirc'||k==='circ'||k==='dpole'){ leadL=6; leadR=6; }
    else if(k==='tline'||k==='mstline'){ leadL=16; leadR=16; }
    else if(k==='battery1'){ leadL=16; leadR=16; }
    else if(k==='rxantenna'||k==='txantenna'){ leadL=8; leadR=8; }
    else if(k==='connector'||k==='jack'||k==='plug'){ leadL=12; leadR=9; }
    else if(k==='open'){ leadL=10; leadR=10; }
    else if(k==='short'){ leadL=16; leadR=16; }
    else if(k==='block'||k==='adc'||k==='dac'||k==='filter'||k==='mixer'||k==='oscillator'||k==='adder'||k==='sacdc'||k==='allpass'||k==='bandpass'||k==='lowpass'||k==='highpass'||k==='bandstop'||k==='twoport'||k==='twoportsplit'||k==='highpass2'||k==='lowpass2'||k==='vallpass'||k==='ngenerator'||k==='vtattenuator'||k==='tdcac'||k==='tacac'||k==='lowpassp'||k==='highpassp'||k==='bandpassp'||k==='bandstopp'||k==='resonantp'||k==='notchp'||k==='trx'||k==='swr'||k==='power'||k==='gridnode'){ leadL=18; leadR=18; }
    else if(k==='dcvsource'||k==='diodetube'||k==='nullor'||k==='elmech'||k==='trarrow'||k==='tdax'){ leadL=14; leadR=14; }
    else if(k==='odsjumper'||k==='cdsjumper'||k==='ldsjumper'||k==='rdsjumper'||k==='nos'||k==='ncs'||k==='spst'||k==='cspst'||k==='oncs'){ leadL=12; leadR=12; }
    else if(k==='notcirc'||k==='wedgeinv'){ leadL=10; leadR=14; }
    else if(k==='dinantenna'||k==='waves'){ leadL=8; leadR=8; }
    else if(k==='cutesw'){ leadL=12; leadR=12; }
    else if(k==='strokediode'){ leadL=10; leadR=10; }
    else if(k==='bnc'||k==='dynode'||k==='harmonics'||k==='tlinestub'||k==='mslstub'||k==='currtap'||k==='barrier'||k==='msport'||k==='msrstub'||k==='iecconn'){ leadL=10; leadR=10; }
    else if(k==='proximeter'){ leadL=10; leadR=10; }
    else if(k==='nv'||k==='ni'||k==='tv'||k==='pvsource'||k==='qiprobe'||k==='bulb'||k==='surge'||k==='squid'||k==='afuse'){ leadL=14; leadR=14; }
    else if(k==='vco'||k==='dsp'||k==='fft'||k==='detector'||k==='saturation'||k==='sigmoid'||k==='phaseshifter'||k==='sdcdc'||k==='camera'||k==='tvset'||k==='fiber'||k==='sdcac'||k==='sacac'||k==='tacdc'||k==='piattenuator'||k==='tattenuator'||k==='vpiattenuator'||k==='biast'||k==='register'||k==='bgenerator'||k==='qgenerator'||k==='cgenerator'||k==='sinetable'||k==='allornothing'||k==='vphaseshifter'||k==='vamp'){ leadL=18; leadR=18; }
    else if(k==='voosource'||k==='ioosource'||k==='qvprobe'||k==='qpprobe'||k==='wbulb'||k==='neonlampcc'||k==='gto'||k==='put'||k==='oosourcetrans'||k==='ooosource'||k==='oosourceatrans'||k==='tlmic'){ leadL=14; leadR=14; }
    else if(k==='pvmodule'){ leadL=16; leadR=16; }
    else if(k==='iloop'||k==='openbarrier'||k==='osjumper'||k==='csjumper'||k==='bareantenna'||k==='acsymbol'||k==='dcsymbol'||k==='match'||k==='iecplug'||k==='iecsocket'||k==='barerxantenna'||k==='baretxantenna'||k==='clockwedge'||k==='photocatode'){ leadL=10; leadR=10; }
    else if(k==='jumper'){ leadL=12; leadR=12; }
    else if(k==='singeneric'||k==='vcobox'||k==='lowpassi'||k==='baretline'){ leadL=18; leadR=18; }
    else if(k==='sresistor'||k==='scapacitor'||k==='sinductor'||k==='choke'||k==='multiwire'){ leadL=16; leadR=16; }
    else if(k==='zzener'||k==='shockley'||k==='bidiode'||k==='gtobar'||k==='agtobar'||k==='igct'||k==='ncpb'||k==='nopbc'||k==='cncs'){ leadL=12; leadR=12; }
    else if(k==='baertty'||k==='vsourceam'||k==='isourceam'||k==='dcisource'||k==='rmeterwa'||k==='iloop2'||k==='neonlampac'||k==='rbuzzer'||k==='nullatorw'||k==='noratorw'||k==='eusurge'||k==='amsurge'){ leadL=14; leadR=14; }
    else if(k==='squarepole'||k==='odiamondpole'||k==='osquarepole'||k==='iecplugl'||k==='iecsocketr'||k==='iecsocketl'||k==='iecplugr'){ leadL=8; leadR=8; }
    else if(k==='bmultiwire'||k==='tmultiwire'||k==='highpassi'||k==='bandpassi'){ leadL=16; leadR=16; }
    else if(k==='onos'||k==='cnos'||k==='ncpbo'||k==='ccsw'){ leadL=12; leadR=12; }
    else if(k==='rmeter'||k==='cvsourcesin'||k==='cisourcesin'||k==='ecsource'){ leadL=14; leadR=14; }
    else if(k==='inputarrow'){ leadL=16; leadR=4; }
    else if(k==='cosw'||k==='ccgsw'||k==='cogsw'){ leadL=12; leadR=12; }
    else if(k==='vsourcec'||k==='isourcec'||k==='cvsourceam'||k==='cisourceam'||k==='sparksgas'||k==='sparkcircle'||k==='cvsourcec'||k==='cisourcec'){ leadL=14; leadR=14; }
    else if(k==='iamp'){ leadL=16; leadR=12; }
    else if(k==='currarrow'||k==='voltarrow'){ leadL=16; leadR=16; }
    line(a,b,...point(-leadL,0)); line(...point(leadR,0),c,e);
    if(k==='C'||k==='cvar'||k==='cpol'||k==='ccute'||k==='ccurve'||k==='capsense'||k==='piezo'||k==='cpe'||k==='fec'){
      if(k==='capsense'){
        stroke(-3,-12,-3,12); stroke(3,-12,3,12);
        stroke(-14,-16,-6,-8); stroke(-6,-8,-11,-8); stroke(-6,-8,-6,-13);
      }else if(k==='ccurve'){
        stroke(-4,-12,-4,12);
        stroke(5,-12,8,-6); stroke(8,-6,8,6); stroke(8,6,5,12);
        text(...point(-12,-2), 10, '+');
      }else if(k==='ccute'){
        stroke(-3,-12,-6,-6); stroke(-6,-6,-6,6); stroke(-6,6,-3,12);
        stroke(3,-12,6,-6); stroke(6,-6,6,6); stroke(6,6,3,12);
      }else if(k==='piezo'){
        stroke(-4,-12,-4,12); stroke(4,-12,4,12);
        stroke(-4,-6,4,-6); stroke(-4,6,4,6);
      }else if(k==='cpe'){
        stroke(-6,-12,-2,12); stroke(2,-12,6,12);
      }else{
        stroke(-3,-12,-3,12);
        if(k==='cpol'){
          stroke(4,-12,4,12); stroke(7,-8,7,8); stroke(7,-8,11,-4); stroke(7,8,11,4);
          text(...point(-10,-2), 10, '+');
        }else stroke(3,-12,3,12);
        if(k==='fec'){ stroke(-8,-4,-8,4); stroke(8,-4,8,4); stroke(-8,0,8,0); }
      }
      if(k==='cvar'){ stroke(-10,10,10,-10); stroke(10,-10,5,-10); stroke(10,-10,10,-5); }
    }else if(k==='lcute'||k==='lvarcute'){
      stroke(-16,0,-12,0);
      stroke(-12,0,-10,-8); stroke(-10,-8,-6,-8); stroke(-6,-8,-4,0);
      stroke(-4,0,-2,-8); stroke(-2,-8,2,-8); stroke(2,-8,4,0);
      stroke(4,0,6,-8); stroke(6,-8,10,-8); stroke(10,-8,12,0);
      stroke(12,0,16,0);
      if(k==='lvarcute'){ stroke(-10,12,10,-12); stroke(10,-12,5,-10); stroke(10,-12,8,-7); }
    }else if(k==='lvareu'){
      for(const q of [-8,8]) stroke(-16,q,16,q);
      for(const p of [-16,16]) stroke(p,-8,p,8);
      stroke(-12,-3,12,-3); stroke(-12,3,12,3);
      stroke(-10,12,10,-12); stroke(10,-12,5,-10); stroke(10,-12,8,-7);
    }else if(k==='lamerican'||k==='lvaram'){
      stroke(-16,0,-12,-7); stroke(-12,-7,-6,7); stroke(-6,7,0,-7); stroke(0,-7,6,7); stroke(6,7,12,-7); stroke(12,-7,16,0);
      if(k==='lvaram'){ stroke(-10,12,10,-12); stroke(10,-12,5,-10); stroke(10,-12,8,-7); }
    }else if(k==='L'||k==='lvar'){
      if(style==='european' && k==='L'){
        for(const q of [-8,8]) stroke(-16,q,16,q);
        for(const p of [-16,16]) stroke(p,-8,p,8);
        stroke(-12,-3,12,-3); stroke(-12,3,12,3);
      }else{
        for(const i of [-16,-8,0,8]){
          stroke(i,0,i+2,-7); stroke(i+2,-7,i+6,-7); stroke(i+6,-7,i+8,0);
        }
      }
      if(k==='lvar'){ stroke(-10,10,10,-10); stroke(10,-10,5,-10); stroke(10,-10,10,-5); }
    }else if(k==='R'||k==='pot'||k==='varistor'||k==='thermistor'||k==='photoR'||k==='rheostat'||k==='vres'||k==='thrp'||k==='thrn'||k==='mov'||k==='memristor'){
      if(style==='american' && (k==='R'||k==='pot'||k==='rheostat'||k==='vres')){
        stroke(-16,0,-12,-7); stroke(-12,-7,-6,7); stroke(-6,7,0,-7); stroke(0,-7,6,7); stroke(6,7,12,-7); stroke(12,-7,16,0);
      }else{
        for(const q of [-6,6]) stroke(-16,q,16,q);
        for(const p of [-16,16]) stroke(p,-6,p,6);
      }
      if(k==='pot'){ stroke(0,-18,0,-6); stroke(-6,-18,6,-18); stroke(0,-18,4,-14); stroke(0,-18,-3,-14); }
      if(k==='rheostat'||k==='vres'){ stroke(-10,12,10,-12); stroke(10,-12,5,-10); stroke(10,-12,8,-7); }
      if(k==='varistor'){ stroke(-16,10,16,-10); stroke(16,-10,10,-8); stroke(16,-10,14,-4); text(...point(0,20), 16, 'U'); }
      if(k==='mov'){ stroke(-16,10,16,-10); stroke(16,-10,10,-8); stroke(16,-10,14,-4); text(...point(0,20), 16, 'U'); }
      if(k==='memristor'){ stroke(-16,-6,-8,-6); stroke(-8,-6,-8,6); stroke(-8,6,-16,6); stroke(-16,6,-16,-6); }
      if(k==='thermistor'){ stroke(-12,12,12,12); text(...point(14,12), 10, 't'); }
      if(k==='thrp'){ stroke(-12,12,12,12); text(...point(16,12), 16, '+t'); }
      if(k==='thrn'){ stroke(-12,12,12,12); text(...point(16,12), 16, '-t'); }
      if(k==='photoR'){ stroke(-8,-14,-3,-19); stroke(8,-14,3,-19); }
    }else if(['D','zener','schottky','led','photoD','tunnel','varicap','tvs','fulldiode','laser','strokediode','strokeschottky','strokezener','stroketunnel','strokephoto','strokeled','strokelaser','strokevarcap','stroketvs'].includes(k)){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='zener'||k==='strokezener'){ stroke(10,-11,10,11); stroke(10,-11,14,-11); stroke(10,11,6,11); }
      else if(k==='schottky'||k==='strokeschottky'){ stroke(10,-11,10,11); stroke(10,-11,6,-6); stroke(10,11,14,6); }
      else if(k==='tvs'||k==='stroketvs'){ stroke(10,-11,10,11); stroke(10,-11,14,-11); stroke(10,11,6,11); }
      else if(k==='varicap'||k==='strokevarcap'){ stroke(8,-11,8,11); stroke(12,-11,12,11); }
      else stroke(10,-11,10,11);
      if(k==='led'||k==='strokeled'){ stroke(2,-14,8,-20); stroke(7,-12,13,-18); }
      if(k==='photoD'||k==='strokephoto'){ stroke(2,-20,8,-14); stroke(7,-18,13,-12); }
      if(k==='tunnel'||k==='stroketunnel'){ stroke(-13,-11,-13,11); stroke(-13,-11,-9,-11); stroke(-13,11,-9,11); }
      if(k==='fulldiode'){ stroke(-8,-8,-8,8); stroke(-8,-8,6,0); stroke(-8,8,6,0); }
      if(k==='strokediode'||k.startsWith('stroke')) stroke(-6,-8,6,8);
      if(k==='laser'||k==='strokelaser'){ stroke(2,-20,8,-14); stroke(7,-18,13,-12); stroke(8,-14,4,-14); stroke(8,-14,8,-18); }
    }else if(k==='fullzener'||k==='fullschottky'||k==='fullled'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      if(k==='fullzener'){ stroke(10,-11,10,11); stroke(10,-11,14,-11); stroke(10,11,6,11); }
      else if(k==='fullschottky'){ stroke(10,-11,10,11); stroke(10,-11,6,-6); stroke(10,11,14,6); }
      else { stroke(10,-11,10,11); stroke(2,-14,8,-20); stroke(7,-12,13,-18); }
    }else if(k==='fullthyristor'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(10,-11,10,11);
      stroke(4,4,4,16); stroke(4,16,12,16);
    }else if(k==='fulltriac'){
      stroke(-10,-10,-10,10); stroke(10,-10,10,10);
      stroke(-10,-10,0,0); stroke(-10,10,0,0);
      stroke(10,-10,0,0); stroke(10,10,0,0);
      for(let i=-7;i<=7;i+=2){
        const half=Math.round(8*(1-Math.abs(i)/8));
        stroke(i,-half,i,half);
      }
      stroke(0,0,0,16); stroke(0,16,10,16);
    }else if(k==='eugas'){
      stroke(-12,-6,12,-6); stroke(12,-6,12,6); stroke(12,6,-12,6); stroke(-12,6,-12,-6);
      stroke(-6,0,-2,0); stroke(2,0,6,0); stroke(-2,-4,-2,4); stroke(2,-4,2,4);
      const [gx,gy]=point(-8,0);
      fill(gx-2,gy-2,gx+2,gy+2);
    }else if(k==='amgas'){
      ringStroke();
      stroke(-8,-6,-2,0); stroke(-8,6,-2,0); stroke(8,-6,2,0); stroke(8,6,2,0);
      const [gx,gy]=point(0,0);
      fill(gx-2,gy-2,gx+2,gy+2);
    }else if(k==='pathnot'||k==='pathbuffer'){
      stroke(-12,-10,-12,10); stroke(-12,-10,8,0); stroke(-12,10,8,0);
      if(k==='pathnot'){ const [bx,by]=point(12,0); ringAt(bx,by,sc(4)); }
    }else if(k==='pathschmitt'||k==='pathinvschmitt'){
      stroke(-14,-12,-14,12); stroke(-14,-12,12,0); stroke(-14,12,12,0);
      stroke(-8,4,-4,4); stroke(-4,4,-4,-4); stroke(-4,-4,2,-4); stroke(2,-4,2,4); stroke(2,4,6,4);
      if(k==='pathinvschmitt'){ const [bx,by]=point(16,0); ringAt(bx,by,sc(4)); }
    }else if(k==='pathtgate'){
      stroke(-16,-12,-16,12); stroke(-16,-12,0,0); stroke(-16,12,0,0);
      stroke(16,-12,16,12); stroke(16,-12,0,0); stroke(16,12,0,0);
      stroke(0,0,0,16);
    }else if(k==='pathdtgate'){
      for(const gx of [-14,14]){
        stroke(gx-12,-10,gx-12,10); stroke(gx-12,-10,gx,0); stroke(gx-12,10,gx,0);
        stroke(gx+12,-10,gx+12,10); stroke(gx+12,-10,gx,0); stroke(gx+12,10,gx,0);
        stroke(gx,0,gx,14);
      }
      stroke(-2,0,2,0);
    }else if(k==='cutesw'){
      stroke(-12,0,-7,0); stroke(7,0,12,0);
      const [cx0,cy0]=point(-5,0), [cx1,cy1]=point(5,0);
      for(const [cx,cy] of [[cx0,cy0],[cx1,cy1]]){
        line(cx-3,cy,cx,cy-3); line(cx,cy-3,cx+3,cy); line(cx+3,cy,cx,cy+3); line(cx,cy+3,cx-3,cy);
      }
      stroke(-5,0,6,-8);
    }else if(k==='S'||k==='switch'){
      stroke(-12,0,-5,0); stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      fill(x0-2,y0-2,x0+2,y0+2); fill(x1-2,y1-2,x1+2,y1+2);
      const st=part.value||'open';
      if(st==='closed') stroke(-5,0,5,0);
      else if(st==='push'){ stroke(-5,0,5,0); stroke(0,-9,0,0); stroke(-5,-9,5,-9); }
      else if(st==='spdt'){ stroke(-5,0,6,-9); stroke(8,7,12,7); }
      else if(st==='toggle'){ stroke(-5,0,7,-8); stroke(7,-8,11,-8); }
      else if(st==='opening'){ stroke(-5,0,8,-9); stroke(8,-9,11,-4); }
      else if(st==='closing'){ stroke(-5,0,5,0); stroke(0,-8,0,0); stroke(-4,-8,4,-8); }
      else stroke(-5,0,8,-9);
    }else if(['esource','gsource','hsource','fsource'].includes(k)){
      stroke(0,-14,14,0); stroke(14,0,0,14); stroke(0,14,-14,0); stroke(-14,0,0,-14);
      if(k==='gsource'||k==='fsource'){ stroke(-6,0,6,0); stroke(6,0,2,-3); stroke(6,0,2,3); }
      else { stroke(-4,-4,-4,4); stroke(-7,0,-1,0); stroke(5,-4,5,4); }
      if(k==='hsource'||k==='fsource') stroke(-10,-10,10,10);
    }else if(['V','I','battery','battery1','sine','square','cvsource','cisource'].includes(k)){
      if(k==='battery1'){
        stroke(-4,-12,-4,12); stroke(4,-7,4,7);
        stroke(-16,0,-4,0); stroke(4,0,16,0);
        text(...point(-10,-10), 10, '+');
      }else if(k==='battery'){
        stroke(-5,-14,-5,14); stroke(2,-8,2,8); stroke(6,-14,6,14);
        stroke(-16,0,-5,0); stroke(6,0,16,0);
        text(...point(-10,-10), 10, '+');
      }else{
        ringStroke();
        if(k==='I'||k==='cisource'){ stroke(-8,0,6,0); stroke(6,0,1,-4); stroke(6,0,1,4); }
        else if(k==='sine'){ stroke(-8,0,-4,-5); stroke(-4,-5,0,0); stroke(0,0,4,5); stroke(4,5,8,0); }
        else if(k==='square'){ stroke(-8,5,-8,-5); stroke(-8,-5,0,-5); stroke(0,-5,0,5); stroke(0,5,8,5); }
        else {
          stroke(-8,-4,-8,4); stroke(-12,0,-4,0);
          stroke(6,-4,6,4);
        }
      }
      if(k==='cvsource'||k==='cisource') stroke(-11,-11,11,11);
    }else if(['ammeter','voltmeter','ohmmeter','wattmeter'].includes(k)){
      ringStroke();
      text(...point(0,1), 18, k==='ammeter'?'A':k==='voltmeter'?'V':k==='ohmmeter'?'R':'W');
    }else if(k==='spring'){
      stroke(-16,0,-14,0);
      for(const i of [-14,-8,-2,4]){
        stroke(i,0,i+1,-8); stroke(i+1,-8,i+3,-8); stroke(i+3,-8,i+4,0);
        stroke(i+4,0,i+5,8); stroke(i+5,8,i+6,8); stroke(i+6,8,i+6,0);
      }
      stroke(10,0,16,0);
    }else if(k==='damper'){
      stroke(-16,0,-10,0); stroke(-10,-9,-10,9); stroke(-10,-9,8,-9); stroke(-10,9,8,9);
      stroke(2,-9,2,9); stroke(2,0,16,0);
    }else if(k==='mass'){
      stroke(-12,-9,12,-9); stroke(12,-9,12,9); stroke(12,9,-12,9); stroke(-12,9,-12,-9);
      stroke(-8,9,-4,13); stroke(-2,9,2,13); stroke(4,9,8,13);
    }else if(k==='fuse'){
      for(const q of [-5,5]) stroke(-14,q,14,q);
      stroke(-14,-5,-14,5); stroke(14,-5,14,5); stroke(-8,0,8,0);
    }else if(k==='lamp'){
      ringStroke();
      stroke(-7,-7,7,7); stroke(-7,7,7,-7);
    }else if(k==='speaker'||k==='buzzer'){
      stroke(-10,-6,-10,6); stroke(-10,-6,-2,-11); stroke(-10,6,-2,11); stroke(-2,-11,-2,11); stroke(3,-5,9,-10); stroke(3,5,9,10);
    }else if(k==='mic'){
      ringStroke();
      stroke(0,14,0,20);
    }else if(k==='crystal'){
      stroke(-5,-11,-5,11); stroke(5,-11,5,11);
      stroke(-11,-7,11,-7); stroke(11,-7,11,7); stroke(11,7,-11,7); stroke(-11,7,-11,-7);
    }else if(k==='antenna'||k==='rxantenna'||k==='txantenna'||k==='dinantenna'){
      if(k==='dinantenna'){
        stroke(0,12,0,4); stroke(-8,4,8,4); stroke(8,4,8,-2); stroke(8,-2,-8,-2); stroke(-8,-2,-8,4);
        stroke(-10,-2,0,-16); stroke(10,-2,0,-16);
      }else{
        stroke(0,12,0,-2); stroke(-12,-2,12,-2); stroke(-10,-2,0,-16); stroke(10,-2,0,-16);
        if(k==='rxantenna'){ stroke(14,-10,4,-10); stroke(4,-10,8,-14); stroke(4,-10,8,-6); }
        if(k==='txantenna'){ stroke(4,-10,14,-10); stroke(14,-10,10,-14); stroke(14,-10,10,-6); }
      }
    }else if(k==='waves'){
      stroke(-14,0,14,0);
      stroke(-10,-7,-6,-1); stroke(-6,-1,-10,5);
      stroke(-2,-7,2,-1); stroke(2,-1,-2,5);
      stroke(6,-7,10,-1); stroke(10,-1,6,5);
    }else if(k==='tline'){
      stroke(-16,-7,16,-7); stroke(-16,5,16,5);
      stroke(-16,-7,-16,5); stroke(16,-7,16,5);
      stroke(-12,-2,12,-2); stroke(-12,2,12,2);
      stroke(0,5,0,11);
      stroke(-8,11,8,11); stroke(-5,14,5,14); stroke(-2,17,2,17);
    }else if(k==='mstline'){
      stroke(-16,-6,16,-6); stroke(16,-6,16,4); stroke(16,4,-16,4); stroke(-16,4,-16,-6);
      stroke(-16,8,16,8);
      for(const p of [-12,-4,4,12]) stroke(p,8,p+4,12);
    }else if(k==='motor'||k==='generator'){
      ringStroke();
      text(...point(0,1), 14, k==='motor'?'M':'G');
    }else if(k==='currarrow'||k==='voltarrow'){
      stroke(-16,0,16,0); stroke(16,0,9,-5); stroke(16,0,9,5);
      if(k==='voltarrow') stroke(-4,-8,-4,8);
    }else if(k==='terminal'||k==='ocirc'||k==='circ'||k==='dpole'){
      const [cx,cy]=point(0,0);
      if(k==='dpole'){
        stroke(0,-7,7,0); stroke(7,0,0,7); stroke(0,7,-7,0); stroke(-7,0,0,-7);
      }else{
        if(k==='circ'||k==='terminal') fill(cx-3,cy-3,cx+3,cy+3);
        ringAt(cx, cy, sc(k==='terminal'?5:6));
      }
    }else if(k==='connector'){
      stroke(-9,-7,7,-7); stroke(-9,7,7,7); stroke(-9,-7,-9,7); stroke(3,-7,9,0); stroke(3,7,9,0);
      stroke(-12,-3,-9,-3); stroke(-12,3,-9,3);
    }else if(k==='jack'){
      stroke(-9,-7,5,-7); stroke(-9,7,5,7); stroke(-9,-7,-9,7); stroke(5,-7,9,0); stroke(5,7,9,0);
      stroke(-12,0,-9,0);
    }else if(k==='plug'){
      stroke(-6,-7,8,-7); stroke(-6,7,8,7); stroke(8,-7,8,7); stroke(-6,-7,-10,0); stroke(-6,7,-10,0);
      stroke(8,0,12,0);
    }else if(k==='short'){
      stroke(-16,0,16,0); stroke(-4,-5,-4,5); stroke(4,-5,4,5);
    }else if(k==='open'){
      const [lx,ly]=point(-6,0), [rx,ry]=point(6,0);
      ringAt(lx, ly, sc(4)); ringAt(rx, ry, sc(4));
    }else if(k==='generic'||k==='xgeneric'||k==='sgeneric'){
      if(k==='sgeneric'){
        const [x1,y1]=point(-14,-8), [x2,y2]=point(14,8);
        fill(Math.min(x1,x2), Math.min(y1,y2), Math.max(x1,x2), Math.max(y1,y2));
      }else{
        stroke(-14,-8,14,-8); stroke(14,-8,14,8); stroke(14,8,-14,8); stroke(-14,8,-14,-8);
      }
      if(k==='xgeneric'){ stroke(-10,-6,10,6); stroke(-10,6,10,-6); }
    }else if(k==='tgeneric'||k==='thermocouple'){
      stroke(-12,8,12,8); stroke(12,8,0,-10); stroke(0,-10,-12,8);
      if(k==='thermocouple') stroke(-6,8,6,8);
    }else if(k==='ageneric'||k==='oscope'){
      ringStroke();
      if(k==='oscope'){ stroke(-8,2,-4,-4); stroke(-4,-4,0,4); stroke(0,4,4,-4); stroke(4,-4,8,2); }
    }else if(k==='viscoelastic'){
      stroke(-16,0,-12,-6); stroke(-12,-6,-8,6); stroke(-8,6,-4,-6); stroke(-4,-6,0,0);
      stroke(0,-8,0,8); stroke(0,-8,10,-8); stroke(0,8,10,8); stroke(6,-8,6,8); stroke(10,0,16,0);
    }else if(k==='lowpass'||k==='highpass'||k==='bandpass'||k==='bandstop'||k==='allpass'||k==='filter'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      if(k==='lowpass'||k==='filter'){ stroke(-12,-6,-4,-6); stroke(-4,-6,4,2); stroke(4,2,12,8); }
      else if(k==='highpass'){ stroke(-12,8,-4,2); stroke(-4,2,4,-6); stroke(4,-6,12,-6); }
      else if(k==='bandpass'){ stroke(-12,6,-6,6); stroke(-6,6,0,-6); stroke(0,-6,6,6); stroke(6,6,12,6); }
      else if(k==='allpass'){ stroke(-12,0,12,0); stroke(4,-6,4,6); }
      else { stroke(-12,-6,-6,-6); stroke(-6,-6,0,6); stroke(0,6,6,-6); stroke(6,-6,12,-6); }
    }else if(k==='adc'||k==='dac'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      if(k==='adc'){
        stroke(-14,2,-11,-4); stroke(-11,-4,-8,2); stroke(-8,2,-5,-4); stroke(-5,-4,-2,2);
        stroke(2,-5,6,-5); stroke(6,-5,6,5); stroke(6,5,10,5); stroke(10,5,10,-5); stroke(10,-5,14,-5);
      }else{
        stroke(-14,-5,-10,-5); stroke(-10,-5,-10,5); stroke(-10,5,-6,5); stroke(-6,5,-6,-5); stroke(-6,-5,-2,-5);
        stroke(2,2,5,-4); stroke(5,-4,8,2); stroke(8,2,11,-4); stroke(11,-4,14,2);
      }
    }else if(k==='mixer'||k==='oscillator'||k==='adder'){
      ringStroke();
      if(k==='mixer'){ stroke(-6,-6,6,6); stroke(-6,6,6,-6); }
      else if(k==='adder'){ stroke(-7,0,7,0); stroke(0,-7,0,7); }
      else { stroke(-8,0,-4,-5); stroke(-4,-5,0,0); stroke(0,0,4,5); stroke(4,5,8,0); }
    }else if(k==='sacdc'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      stroke(-14,0,-11,-5); stroke(-11,-5,-8,0); stroke(-8,0,-5,5); stroke(-5,5,-2,0);
      stroke(0,-8,0,8);
      stroke(4,-4,14,-4); stroke(6,4,12,4);
    }else if(k==='block'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      if(String(part.value||'').toLowerCase()==='amp'){
        stroke(-10,-7,-10,7); stroke(-10,-7,8,0); stroke(-10,7,8,0);
        text(...point(-6,-3), 8, '+'); text(...point(-6,5), 8, '-');
      }else{
        stroke(-14,0,-10,-3); stroke(-14,0,-10,3);
        stroke(10,-3,14,0); stroke(10,3,14,0);
        text(...point(0,1), 24, part.value||'H');
      }
    }else if(k==='thyristor'||k==='strokethyristor'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      stroke(10,-11,10,11);
      if(k==='strokethyristor') stroke(-6,-8,6,8);
      stroke(4,4,4,16); stroke(4,16,12,16);
    }else if(k==='triac'){
      stroke(-10,-10,-10,10); stroke(10,-10,10,10);
      stroke(-10,-10,0,0); stroke(-10,10,0,0);
      stroke(10,-10,0,0); stroke(10,10,0,0);
      stroke(0,0,0,16); stroke(0,16,10,16);
    }else if(k==='solar'){
      stroke(-5,-14,-5,14); stroke(2,-8,2,8); stroke(6,-14,6,14);
      stroke(-16,0,-5,0); stroke(6,0,16,0);
      stroke(-2,-18,4,-24); stroke(4,-16,10,-22);
    }else if(k==='nullator'||k==='norator'){
      ringStroke();
      if(k==='nullator') stroke(-10,0,10,0);
      else { stroke(-4,-8,-4,8); stroke(4,-8,4,8); }
    }else if(k==='inerter'){
      ringStroke();
      stroke(-16,0,-14,0); stroke(14,0,16,0); stroke(-6,0,6,0);
    }else if(k==='reed'){
      stroke(-14,-8,14,-8); stroke(14,-8,14,8); stroke(14,8,-14,8); stroke(-14,8,-14,-8);
      stroke(-8,0,-3,0); stroke(3,0,8,0); stroke(-3,0,5,-6);
    }else if(k==='smeter'){
      stroke(-12,-12,12,-12); stroke(12,-12,12,12); stroke(12,12,-12,12); stroke(-12,12,-12,-12);
      text(...point(0,1), 14, 'M');
    }else if(k==='wfuse'){
      stroke(-14,0,-10,-6); stroke(-10,-6,-4,6); stroke(-4,6,2,-6); stroke(2,-6,8,6); stroke(8,6,14,0);
    }else if(k==='sparkgap'){
      stroke(-12,-8,-4,0); stroke(-12,8,-4,0); stroke(12,-8,4,0); stroke(12,8,4,0);
    }else if(k==='neon'){
      ringStroke();
      stroke(-6,-6,-6,6); stroke(6,-6,6,6);
    }else if(k==='jumper'){
      stroke(-12,0,-4,0); stroke(4,0,12,0);
      stroke(-4,0,-4,-8); stroke(-4,-8,4,-8); stroke(4,-8,4,0);
      stroke(-4,-2,-4,2); stroke(4,-2,4,2);
    }else if(k==='bnc'){
      const [bx,by]=hub();
      ringAt(bx, by, sc(8)); ringAt(bx, by, sc(3));
      stroke(0,8,0,14);
    }else if(k==='dynode'){
      stroke(-8,-10,-8,10); stroke(-8,-10,2,-8); stroke(2,-8,8,-2);
      stroke(8,-2,8,2); stroke(8,2,2,8); stroke(2,8,-8,10);
    }else if(k==='harmonics'){
      stroke(-12,8,12,8);
      stroke(-8,8,-8,0); stroke(0,8,0,-4); stroke(8,8,8,-8);
    }else if(k==='tlinestub'){
      stroke(-6,-6,8,-6); stroke(-6,6,8,6); stroke(8,-6,8,6);
      stroke(-10,-6,-6,-6); stroke(-10,6,-6,6);
    }else if(k==='mslstub'){
      stroke(-10,-6,10,-6); stroke(10,-6,10,6); stroke(10,6,-10,6); stroke(-10,6,-10,-6);
      stroke(-10,10,10,10);
      stroke(-8,10,-4,14); stroke(-2,10,2,14); stroke(4,10,8,14);
    }else if(k==='nv'||k==='ni'){
      ringStroke();
      stroke(-9,3,-6,-4); stroke(-6,-4,-2,4); stroke(-2,4,2,-4); stroke(2,-4,6,3); stroke(6,3,9,-1);
      if(k==='ni'){ stroke(-4,-8,5,-8); stroke(5,-8,1,-10); stroke(5,-8,1,-6); }
    }else if(k==='tv'){
      ringStroke();
      stroke(-7,5,0,-6); stroke(0,-6,7,5); stroke(7,5,-7,5);
    }else if(k==='pvsource'){
      ringStroke();
      stroke(-8,-2,-8,2); stroke(-12,0,-4,0); stroke(6,-4,6,4);
      stroke(-2,-16,4,-22); stroke(4,-14,10,-20);
    }else if(k==='qiprobe'){
      stroke(-10,-10,10,-10); stroke(10,-10,10,10); stroke(10,10,-10,10); stroke(-10,10,-10,-10);
      text(...point(0,1), 14, 'I');
    }else if(k==='currtap'){
      stroke(-10,0,-6,0); stroke(6,0,10,0);
      stroke(-6,-7,-6,7); stroke(-6,7,6,7); stroke(6,7,6,-7); stroke(6,-7,-6,-7);
      stroke(0,7,0,12);
    }else if(k==='afuse'){
      stroke(-14,-5,8,-5); stroke(8,-5,8,5); stroke(8,5,-14,5); stroke(-14,5,-14,-5);
      stroke(-8,0,4,0); stroke(8,-5,14,-5); stroke(8,5,14,5);
    }else if(k==='squid'){
      ringStroke();
      stroke(-6,-6,-2,-2); stroke(-6,-2,-2,-6); stroke(2,2,6,6); stroke(2,6,6,2);
    }else if(k==='barrier'){
      stroke(-6,-14,-6,14); stroke(6,-14,6,14);
      stroke(-6,-10,6,-4); stroke(-6,-2,6,4); stroke(-6,6,6,12);
    }else if(k==='bulb'){
      ringStroke();
      stroke(-8,5,-8,-1); stroke(-8,-1,-4,-6); stroke(-4,-6,0,-1);
      stroke(0,-1,4,-6); stroke(4,-6,8,-1); stroke(8,-1,8,5);
    }else if(k==='surge'){
      ringStroke();
      stroke(-8,0,-3,0); stroke(3,0,8,0); stroke(-3,-5,-3,5); stroke(3,-5,3,5);
      fill(...point(-1,-1), ...point(1,1));
    }else if(k==='iecconn'){
      stroke(-8,-7,-8,7); stroke(-8,-7,2,-7); stroke(-8,7,2,7); stroke(2,-7,8,0); stroke(2,7,8,0);
      stroke(8,-4,8,4);
    }else if(k==='proximeter'){
      stroke(-10,0,-8,0); stroke(8,0,10,0);
      stroke(-8,-8,8,-8); stroke(8,-8,8,8); stroke(8,8,-8,8); stroke(-8,8,-8,-8);
      stroke(-5,-3,5,-3); stroke(-5,3,5,3);
    }else if(k==='msport'){
      const [mx,my]=hub();
      ringAt(mx, my, sc(5));
      stroke(5,0,10,0);
    }else if(k==='msrstub'){
      stroke(-10,0,0,0);
      stroke(0,0,11,-8); stroke(0,0,13,-3); stroke(0,0,13,3); stroke(0,0,11,8);
      stroke(11,-8,13,-3); stroke(13,-3,13,3); stroke(13,3,11,8);
    }else if(k==='vco'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      stroke(-12,0,-8,-5); stroke(-8,-5,-4,0); stroke(-4,0,0,5); stroke(0,5,4,0);
      stroke(6,4,12,-4); stroke(12,-4,7,-3); stroke(12,-4,11,1);
    }else if(k==='pvmodule'){
      stroke(-16,-12,16,-12); stroke(16,-12,16,12); stroke(16,12,-16,12); stroke(-16,12,-16,-12);
      stroke(-6,-12,-6,12); stroke(6,-12,6,12);
      stroke(-12,-8,-12,8); stroke(12,-8,12,8);
      stroke(-4,-18,2,-24); stroke(2,-16,8,-22);
    }else if(k==='voosource'||k==='ioosource'){
      const [ox,oy]=hub();
      ringAt(ox-sc(6), oy, sc(8)); ringAt(ox+sc(6), oy, sc(8));
      if(k==='ioosource'){ stroke(-2,0,4,0); stroke(4,0,0,-3); stroke(4,0,0,3); }
      else { stroke(-10,-2,-10,2); stroke(-12,0,-6,0); stroke(8,-4,8,4); }
    }else if(k==='qvprobe'||k==='qpprobe'){
      stroke(-10,-10,10,-10); stroke(10,-10,10,10); stroke(10,10,-10,10); stroke(-10,10,-10,-10);
      text(...point(0,1), 14, k==='qvprobe'?'V':'P');
    }else if(k==='iloop'){
      stroke(-10,0,10,0);
      const [ix,iy]=point(0,-12);
      ringAt(ix, iy, sc(8));
      stroke(0,-4,0,-8);
    }else if(k==='openbarrier'){
      stroke(-6,-14,-6,-4); stroke(-6,4,-6,14);
      stroke(6,-14,6,-4); stroke(6,4,6,14);
      stroke(-6,-10,6,-6); stroke(-6,8,6,12);
    }else if(k==='wbulb'){
      ringStroke();
      stroke(-9,5,-9,-3); stroke(-9,-3,-5,-3); stroke(-5,-3,-5,5); stroke(-5,5,-1,5);
      stroke(-1,5,-1,-3); stroke(-1,-3,3,-3); stroke(3,-3,3,5); stroke(3,5,7,5);
      stroke(7,5,7,-3); stroke(7,-3,9,4);
    }else if(k==='neonlampcc'){
      ringStroke();
      stroke(-7,-7,-3,-4); stroke(-7,7,-3,4); stroke(-3,-4,-3,4);
      stroke(7,-7,3,-4); stroke(7,7,3,4); stroke(3,-4,3,4);
    }else if(k==='gto'||k==='fullgto'||k==='strokegto'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='fullgto') for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(10,-11,10,11);
      if(k==='strokegto') stroke(-6,-8,6,8);
      stroke(4,2,4,16); stroke(4,16,14,16);
      stroke(10,8,14,12); stroke(10,16,14,12);
    }else if(k==='put'||k==='fullput'||k==='strokeput'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='fullput') for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(10,-11,10,11);
      if(k==='strokeput') stroke(-6,-8,6,8);
      stroke(-10,-6,-10,-16); stroke(-10,-16,2,-16);
    }else if(k==='osjumper'||k==='csjumper'){
      stroke(-10,-4,-4,-4); stroke(-4,-4,-4,4); stroke(-4,4,-10,4); stroke(-10,4,-10,-4);
      stroke(4,-4,10,-4); stroke(10,-4,10,4); stroke(10,4,4,4); stroke(4,4,4,-4);
      if(k==='csjumper'){ stroke(-4,-1,4,-1); stroke(-4,1,4,1); }
    }else if(k==='fiber'){
      stroke(-16,-9,-16,9); stroke(16,-9,16,9);
      stroke(-16,-6,-10,-2); stroke(-10,-2,-4,-6); stroke(-4,-6,2,-2); stroke(2,-2,8,-6); stroke(8,-6,16,-2);
      stroke(-16,2,-10,6); stroke(-10,6,-4,2); stroke(-4,2,2,6); stroke(2,6,8,2); stroke(8,2,16,6);
    }else if(k==='bareantenna'){
      stroke(0,8,0,-16); stroke(-10,-4,0,-16); stroke(10,-4,0,-16);
    }else if(k==='oosourcetrans'||k==='ooosource'||k==='oosourceatrans'){
      const [ox,oy]=hub();
      if(k==='ooosource'){
        ringAt(ox, oy-sc(6), sc(7)); ringAt(ox-sc(7), oy+sc(5), sc(7)); ringAt(ox+sc(7), oy+sc(5), sc(7));
      }else{
        ringAt(ox-sc(7), oy, sc(8)); ringAt(ox+sc(7), oy, sc(8));
        if(k==='oosourceatrans') stroke(0,-10,0,10);
      }
      stroke(-11,-2,-8,3); stroke(-8,3,-5,-2); stroke(-5,-2,-11,-2);
      stroke(6,-3,10,-3); stroke(8,-3,8,4); stroke(8,1,5,4); stroke(8,1,11,4);
    }else if(k==='tlmic'){
      ringStroke();
      stroke(0,-8,0,8);
    }else if(k==='iecplug'){
      stroke(-8,-6,4,-6); stroke(-8,6,4,6); stroke(4,-6,10,0); stroke(4,6,10,0);
      stroke(-8,-6,-8,6);
    }else if(k==='iecsocket'){
      stroke(-8,-7,-8,7); stroke(-8,-7,6,-7); stroke(-8,7,6,7);
      stroke(6,-4,6,4);
    }else if(k==='barerxantenna'||k==='baretxantenna'){
      stroke(0,8,0,-16); stroke(-10,-4,0,-16); stroke(10,-4,0,-16);
      if(k==='barerxantenna'){ stroke(14,-8,6,-8); stroke(6,-8,10,-12); stroke(6,-8,10,-4); }
      else { stroke(6,-8,14,-8); stroke(14,-8,10,-12); stroke(14,-8,10,-4); }
    }else if(k==='clockwedge'){
      stroke(-8,-8,-8,8); stroke(-8,-8,8,0); stroke(-8,8,8,0);
    }else if(k==='photocatode'){
      stroke(-8,-10,-8,10); stroke(-8,-10,4,-8); stroke(4,-8,8,-2);
      stroke(8,-2,8,2); stroke(8,2,4,8); stroke(4,8,-8,10);
      stroke(-16,-16,-10,-10); stroke(-16,-16,-16,-12); stroke(-16,-16,-12,-16);
    }else if(k==='sdcac'||k==='sacac'||k==='tacdc'||k==='piattenuator'||k==='tattenuator'||k==='vpiattenuator'||k==='biast'||k==='register'||k==='bgenerator'||k==='qgenerator'||k==='cgenerator'||k==='sinetable'||k==='allornothing'||k==='vphaseshifter'||k==='vamp'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      if(k==='sdcac'){ stroke(-14,-4,-6,-4); stroke(-14,3,-6,3); stroke(-1,0,5,-4); stroke(5,-4,11,0); stroke(11,0,5,4); stroke(5,4,-1,0); }
      else if(k==='sacac'){ stroke(-14,0,-11,-4); stroke(-11,-4,-8,0); stroke(-8,0,-5,4); stroke(-5,4,-2,0); stroke(2,0,5,-4); stroke(5,-4,8,0); stroke(8,0,11,4); stroke(11,4,14,0); }
      else if(k==='tacdc'){ stroke(-14,-6,-11,-9); stroke(-11,-9,-8,-6); stroke(-8,-6,-5,-3); stroke(-5,-3,-2,-6); stroke(-14,2,-11,-1); stroke(-11,-1,-8,2); stroke(-8,2,-5,5); stroke(2,-4,12,-4); stroke(4,4,10,4); }
      else if(k==='piattenuator'||k==='vpiattenuator'){ stroke(-12,-6,12,-6); stroke(-12,6,12,6); stroke(-8,-6,-8,6); stroke(8,-6,8,6); if(k==='vpiattenuator'){ stroke(-10,8,10,-8); stroke(10,-8,6,-6); stroke(10,-8,8,-3); } }
      else if(k==='tattenuator'){ stroke(-12,0,12,0); stroke(0,0,0,8); stroke(-4,8,4,8); }
      else if(k==='biast'){ stroke(-12,0,12,0); stroke(0,-8,0,8); stroke(-6,-8,6,-8); }
      else if(k==='register'){ stroke(-12,-6,12,-6); stroke(12,-6,12,6); stroke(12,6,-12,6); stroke(-12,6,-12,-6); stroke(-12,-6,12,6); }
      else if(k==='bgenerator'){ text(...point(0,1), 16, 'G'); }
      else if(k==='qgenerator'){ stroke(-6,-6,-6,6); stroke(6,-6,6,6); stroke(-10,0,-6,0); stroke(6,0,10,0); }
      else if(k==='cgenerator'){ stroke(-10,4,-10,-4); stroke(-10,-4,-2,-4); stroke(-2,-4,-2,4); stroke(-2,4,6,4); stroke(6,4,6,-4); stroke(6,-4,12,-4); }
      else if(k==='sinetable'){ stroke(-12,2,-8,-2); stroke(-8,-2,-4,2); stroke(-4,2,0,6); stroke(0,6,4,2); stroke(6,-6,12,-6); stroke(6,0,12,0); stroke(6,6,12,6); }
      else if(k==='allornothing'){ stroke(-12,6,-2,6); stroke(-2,6,-2,-6); stroke(-2,-6,12,-6); }
      else if(k==='vphaseshifter'){ stroke(-12,0,-8,-5); stroke(-8,-5,-4,0); stroke(-4,0,0,5); stroke(0,5,4,0); stroke(-10,8,10,-8); stroke(10,-8,6,-6); stroke(10,-8,8,-4); }
      else { stroke(-10,-7,-10,7); stroke(-10,-7,10,0); stroke(-10,7,10,0); stroke(-6,8,8,-6); }
    }else if(k==='dsp'||k==='fft'||k==='detector'||k==='saturation'||k==='sigmoid'||k==='phaseshifter'||k==='sdcdc'||k==='camera'||k==='tvset'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      if(k==='dsp'){ stroke(-12,-6,-12,6); stroke(-12,-6,-6,-6); stroke(-12,0,-7,0); stroke(-12,6,-6,6); stroke(2,-6,2,6); stroke(2,-6,8,-6); stroke(2,6,8,6); stroke(8,-6,8,0); }
      else if(k==='fft'){ stroke(-12,7,-12,-7); stroke(-6,7,-6,-2); stroke(0,7,0,1); stroke(6,7,6,3); stroke(12,7,12,5); }
      else if(k==='detector'){ stroke(-8,-6,-8,6); stroke(-8,-6,6,0); stroke(-8,6,6,0); stroke(6,-6,6,6); }
      else if(k==='saturation'){ stroke(-12,6,-4,6); stroke(-4,6,2,-4); stroke(2,-4,12,-4); }
      else if(k==='sigmoid'){ stroke(-12,6,-6,4); stroke(-6,4,-2,-2); stroke(-2,-2,4,-5); stroke(4,-5,12,-6); }
      else if(k==='phaseshifter'){ stroke(-12,-3,-9,-7); stroke(-9,-7,-6,-3); stroke(-6,-3,-3,1); stroke(-3,1,0,-3); stroke(-6,5,-3,1); stroke(-3,1,0,5); stroke(0,5,3,1); stroke(3,1,6,5); stroke(8,-6,14,-6); stroke(14,-6,11,-8); stroke(14,-6,11,-4); }
      else if(k==='sdcdc'){ stroke(-14,-4,-6,-4); stroke(-14,3,-6,3); stroke(-2,-6,6,0); stroke(6,0,-2,6); stroke(8,-4,14,-4); stroke(8,3,14,3); }
      else if(k==='camera'){ const [cx,cy]=hub(); ringAt(cx+sc(2), cy, sc(6)); stroke(-14,-6,-8,-6); stroke(-14,6,-8,6); }
      else { stroke(-12,-6,12,-6); stroke(12,-6,12,6); stroke(12,6,-12,6); stroke(-12,6,-12,-6); stroke(0,-12,0,-6); }
    }else if(k==='twoport'||k==='twoportsplit'||k==='highpass2'||k==='lowpass2'||k==='vallpass'||k==='ngenerator'||k==='vtattenuator'||k==='tdcac'||k==='tacac'||k==='lowpassp'||k==='highpassp'||k==='bandpassp'||k==='bandstopp'||k==='resonantp'||k==='notchp'||k==='trx'||k==='swr'||k==='power'||k==='gridnode'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      if(k==='twoport'){ stroke(-14,0,-10,-3); stroke(-14,0,-10,3); stroke(10,-3,14,0); stroke(10,3,14,0); text(...point(0,1), 20, part.value||'TP'); }
      else if(k==='twoportsplit'){ stroke(-18,12,18,-12); text(...point(-6,-5), 12, 'A'); text(...point(6,5), 12, 'B'); }
      else if(k==='highpass2'){ stroke(-12,6,-6,6); stroke(-6,6,-6,-4); stroke(-6,-4,4,-4); stroke(4,-4,4,6); stroke(4,6,12,6); }
      else if(k==='lowpass2'){ stroke(-12,-4,-6,-4); stroke(-6,-4,-6,6); stroke(-6,6,4,6); stroke(4,6,4,-4); stroke(4,-4,12,-4); }
      else if(k==='vallpass'){ stroke(-12,0,12,0); stroke(4,-6,4,6); stroke(-10,8,10,-8); stroke(10,-8,6,-6); stroke(10,-8,8,-4); }
      else if(k==='ngenerator'){ text(...point(0,1), 16, part.value||'G'); stroke(-12,6,12,6); }
      else if(k==='vtattenuator'){ stroke(-12,0,12,0); stroke(0,0,0,8); stroke(-4,8,4,8); stroke(-10,8,10,-8); stroke(10,-8,6,-6); stroke(10,-8,8,-4); }
      else if(k==='tdcac'||k==='tacac'){ stroke(-14,-6,-11,-9); stroke(-11,-9,-8,-6); stroke(-8,-6,-5,-3); stroke(-5,-3,-2,-6); stroke(-14,0,-11,-3); stroke(-11,-3,-8,0); stroke(-14,6,-11,3); stroke(-11,3,-8,6); if(k==='tdcac'){ stroke(2,-4,12,-4); stroke(4,4,10,4); } else { stroke(2,0,5,-4); stroke(5,-4,8,0); stroke(8,0,11,4); stroke(11,4,14,0); } }
      else if(k==='lowpassp'||k==='highpassp'||k==='bandpassp'||k==='bandstopp'||k==='resonantp'||k==='notchp'){
        stroke(-14,8,-14,-8); stroke(-14,8,14,8);
        stroke(-10,8,-10,6); stroke(-4,8,-4,6); stroke(2,8,2,6); stroke(8,8,8,6);
        if(k==='lowpassp'){ stroke(-12,-4,-4,-4); stroke(-4,-4,4,2); stroke(4,2,12,6); }
        else if(k==='highpassp'){ stroke(-12,6,-4,2); stroke(-4,2,4,-4); stroke(4,-4,12,-4); }
        else if(k==='bandpassp'){ stroke(-12,4,-6,4); stroke(-6,4,0,-5); stroke(0,-5,6,4); stroke(6,4,12,4); }
        else if(k==='bandstopp'){ stroke(-12,-4,-6,-4); stroke(-6,-4,0,5); stroke(0,5,6,-4); stroke(6,-4,12,-4); }
        else if(k==='resonantp'){ stroke(-12,4,-6,4); stroke(-6,4,0,-6); stroke(0,-6,6,4); stroke(6,4,12,4); stroke(0,-6,0,8); }
        else { stroke(-12,-4,-4,-4); stroke(-4,-4,0,6); stroke(0,6,4,-4); stroke(4,-4,12,-4); }
      }
      else if(k==='trx'){ stroke(-12,-6,-12,6); stroke(-12,-6,0,0); stroke(-12,6,0,0); stroke(4,-4,12,-4); stroke(4,4,12,4); stroke(8,-4,8,4); }
      else if(k==='swr'){ stroke(-10,6,-10,-6); stroke(-10,6,10,6); stroke(-4,2,-4,6); stroke(2,0,2,6); stroke(8,-3,8,6); text(...point(0,-6), 16, 'SWR'); }
      else if(k==='power'){ stroke(-10,-4,-4,-4); stroke(-10,4,-6,4); stroke(-2,0,2,-4); stroke(2,-4,6,0); stroke(6,0,2,4); stroke(2,4,-2,0); stroke(8,-4,12,-4); stroke(9,4,11,4); }
      else { stroke(-12,8,8,-8); stroke(-8,10,12,-6); stroke(-14,4,4,-10); stroke(-6,12,12,-2); }
    }else if(k==='dcvsource'){
      ringStroke();
      stroke(-7,-2,-7,2); stroke(-9,0,-3,0); stroke(4,-4,4,4);
    }else if(k==='diodetube'){
      ringStroke();
      stroke(0,-14,0,-6); stroke(-8,-6,8,-6); stroke(-8,6,8,6); stroke(0,6,0,14);
    }else if(k==='nullor'){
      const [nx,ny]=hub();
      ringAt(nx-sc(7), ny, sc(6)); ringAt(nx+sc(7), ny, sc(6));
      stroke(4,-3,10,0); stroke(10,0,4,3);
    }else if(k==='odsjumper'||k==='cdsjumper'||k==='ldsjumper'||k==='rdsjumper'){
      stroke(-12,-5,-6,-5); stroke(-6,-5,-6,5); stroke(-6,5,-12,5); stroke(-12,5,-12,-5);
      stroke(6,-5,12,-5); stroke(12,-5,12,5); stroke(12,5,6,5); stroke(6,5,6,-5);
      if(k==='cdsjumper'){ stroke(-6,-2,6,-2); stroke(-6,2,6,2); }
      if(k==='ldsjumper'){ stroke(-6,-2,0,-2); stroke(-6,2,0,2); stroke(0,-5,0,5); }
      if(k==='rdsjumper'){ stroke(0,-2,6,-2); stroke(0,2,6,2); stroke(0,-5,0,5); }
    }else if(k==='nos'||k==='ncs'||k==='spst'||k==='cspst'||k==='oncs'){
      stroke(-12,0,-5,0); stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      ringAt(x0,y0,2); ringAt(x1,y1,2);
      if(k==='ncs'||k==='cspst'){ stroke(-5,0,5,0); stroke(0,-8,0,0); }
      else if(k==='oncs'){ stroke(-5,0,6,-8); stroke(6,-8,10,-8); stroke(8,-12,8,-4); }
      else stroke(-5,0,6,-8);
    }else if(k==='trarrow'){
      stroke(-8,-6,8,0); stroke(8,0,-8,6); stroke(-8,6,-8,-6);
    }else if(k==='tdax'){
      stroke(-14,-6,14,-6); stroke(-14,6,14,6);
      stroke(8,-6,12,0); stroke(12,0,8,6);
      stroke(-12,0,-6,0); stroke(-6,0,-9,-3); stroke(-6,0,-9,3);
    }else if(k==='notcirc'){
      stroke(-8,-8,-8,8); stroke(-8,-8,6,0); stroke(-8,8,6,0);
      ringAt(...point(10,0), sc(4));
    }else if(k==='wedgeinv'){
      stroke(-10,-9,-10,9); stroke(-10,-9,6,0); stroke(-10,9,6,0);
      stroke(6,-6,14,0); stroke(6,6,14,0); stroke(6,-6,6,6);
    }else if(k==='elmech'){
      ringStroke();
      stroke(-6,-6,6,-6); stroke(6,-6,6,6); stroke(6,6,-6,6); stroke(-6,6,-6,-6);
    }else if(k==='acsymbol'){
      stroke(-12,0,-8,-6); stroke(-8,-6,-4,0); stroke(-4,0,0,6); stroke(0,6,4,0); stroke(4,0,8,-6); stroke(8,-6,12,0);
    }else if(k==='dcsymbol'){
      stroke(-12,-4,12,-4); stroke(-12,4,-7,4); stroke(-4,4,1,4); stroke(4,4,12,4);
    }else if(k==='match'){
      const [mx,my]=hub();
      ringAt(mx, my, sc(7));
      stroke(0,7,0,12); stroke(-5,12,5,12); stroke(-3,15,3,15);
    }else if(k==='singeneric'){
      stroke(-14,-8,14,-8); stroke(14,-8,14,8); stroke(14,8,-14,8); stroke(-14,8,-14,-8);
      stroke(-8,0,-4,-5); stroke(-4,-5,0,0); stroke(0,0,4,5); stroke(4,5,8,0);
    }else if(k==='sresistor'){
      for(const q of [-6,6]) stroke(-16,q,16,q);
      for(const p of [-16,16]) stroke(p,-6,p,6);
      stroke(-10,-16,-4,-10); stroke(-4,-10,-8,-10); stroke(-4,-10,-4,-14);
      stroke(10,-16,4,-10); stroke(4,-10,8,-10); stroke(4,-10,4,-14);
    }else if(k==='scapacitor'){
      stroke(-3,-12,-3,12); stroke(3,-12,3,12);
      stroke(-10,-16,-4,-10); stroke(-4,-10,-8,-10); stroke(-4,-10,-4,-14);
      stroke(10,-16,4,-10); stroke(4,-10,8,-10); stroke(4,-10,4,-14);
    }else if(k==='sinductor'||k==='choke'){
      stroke(-16,0,-12,0);
      stroke(-12,0,-10,-8); stroke(-10,-8,-6,-8); stroke(-6,-8,-4,0);
      stroke(-4,0,-2,-8); stroke(-2,-8,2,-8); stroke(2,-8,4,0);
      stroke(4,0,6,-8); stroke(6,-8,10,-8); stroke(10,-8,12,0);
      stroke(12,0,16,0);
      if(k==='choke') stroke(-12,-12,12,-12);
      else {
        stroke(-14,-22,-6,-12); stroke(-6,-12,-12,-12); stroke(-6,-12,-6,-18);
        stroke(14,-22,6,-12); stroke(6,-12,12,-12); stroke(6,-12,6,-18);
      }
    }else if(k==='zzener'||k==='fullzzener'||k==='strokezzener'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='fullzzener') for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(10,-11,10,11); stroke(10,-11,14,-7); stroke(10,11,14,7);
      if(k==='strokezzener') stroke(-6,-8,6,8);
    }else if(k==='fulllaser'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(10,-11,10,11);
      stroke(2,-20,8,-14); stroke(7,-18,13,-12); stroke(8,-14,4,-14); stroke(8,-14,8,-18);
    }else if(k==='fulltunnel'||k==='fullphoto'||k==='fullvarcap'||k==='fulltvs'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      if(k==='fulltvs'){ stroke(10,-11,10,11); stroke(10,-11,14,-11); stroke(10,11,6,11); }
      else if(k==='fullvarcap'){ stroke(8,-11,8,11); stroke(12,-11,12,11); }
      else stroke(10,-11,10,11);
      if(k==='fulltunnel'){ stroke(-13,-11,-13,11); stroke(-13,-11,-9,-11); stroke(-13,11,-9,11); }
      if(k==='fullphoto'){ stroke(2,-20,8,-14); stroke(7,-18,13,-12); }
    }else if(k==='shockley'||k==='fullshockley'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='fullshockley') for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(11,-12,11,-5); stroke(11,5,11,12); stroke(5,-5,5,5); stroke(11,-5,11,-9); stroke(11,5,11,9);
    }else if(k==='bidiode'||k==='fullbidiode'){
      stroke(-12,-8,-12,8); stroke(12,-8,12,8);
      stroke(-12,-8,0,0); stroke(-12,8,0,0);
      stroke(12,-8,0,0); stroke(12,8,0,0);
      if(k==='fullbidiode') for(let i=-8;i<=8;i+=2){
        const half=Math.round(7*(1-Math.abs(i)/9));
        stroke(i,-half,i,half);
      }
    }else if(k==='gtobar'||k==='agtobar'||k==='igct'||k==='fullgtobar'||k==='fullagtobar'||k==='fulligct'||k==='strokegtobar'||k==='strokeagtobar'||k==='strokeigct'){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='fullgtobar'||k==='fullagtobar'||k==='fulligct') for(let i=-8;i<=6;i+=2){
        const half=Math.round(10*(6-i)/14);
        stroke(i,-half,i,half);
      }
      stroke(10,-11,10,11);
      if(k==='strokegtobar'||k==='strokeagtobar'||k==='strokeigct') stroke(-6,-8,6,8);
      if(k==='agtobar'||k==='fullagtobar'||k==='strokeagtobar'){ stroke(-4,2,-4,16); stroke(-8,16,0,16); }
      else { stroke(4,2,4,16); stroke(0,16,8,16); }
      if(k==='igct'||k==='fulligct'||k==='strokeigct'){ const [gx,gy]=point(4,16); ringAt(gx, gy, sc(3)); }
    }else if(k==='baertty'){
      stroke(-4,-12,-4,12); stroke(4,-7,4,7);
      stroke(-16,0,-4,0); stroke(4,0,16,0);
      stroke(-12,-8,-8,-4); stroke(-8,-4,-12,-4); stroke(-12,-4,-8,-8);
    }else if(k==='vsourceam'||k==='isourceam'||k==='dcisource'||k==='rmeterwa'||k==='nullatorw'||k==='noratorw'){
      if(k==='dcisource'){
        const [cx,cy]=hub();
        const rad=sc(14);
        let prev=null;
        for(let i=4;i<=13;i++){
          const a=i*Math.PI/8;
          const pt=[Math.round(cx+rad*Math.cos(a)), Math.round(cy+rad*Math.sin(a))];
          if(prev) line(prev[0], prev[1], pt[0], pt[1]);
          prev=pt;
        }
      }else if(k!=='nullatorw' && k!=='noratorw') ringStroke();
      if(k==='vsourceam'){ stroke(-6,-3,-6,3); stroke(-9,0,-3,0); stroke(5,-3,5,3); }
      if(k==='isourceam'||k==='dcisource'){ stroke(-8,0,6,0); stroke(6,0,1,-4); stroke(6,0,1,4); }
      if(k==='rmeterwa'){ text(...point(0,1), 14, 'M'); stroke(-8,8,8,-8); stroke(8,-8,3,-8); stroke(8,-8,8,-3); }
      if(k==='nullatorw'){ const [cx,cy]=hub(); ringAt(cx, cy, sc(8)); }
      if(k==='noratorw'){ const [cx,cy]=hub(); ringAt(cx-sc(5), cy, sc(7)); ringAt(cx+sc(5), cy, sc(7)); }
    }else if(k==='iloop2'){
      stroke(-14,0,-6,0); stroke(6,0,14,0);
      const [cx,cy]=hub();
      ringAt(cx, cy, sc(6));
      stroke(-2,-2,2,2); stroke(-2,2,2,-2);
    }else if(k==='neonlampac'){
      ringStroke();
      stroke(-7,-6,-3,-3); stroke(-7,6,-3,3); stroke(-3,-3,-3,3);
      stroke(6,-6,6,6);
    }else if(k==='rbuzzer'){
      stroke(10,-6,10,6); stroke(10,-6,2,-11); stroke(10,6,2,11); stroke(2,-11,2,11);
      stroke(-3,-5,-9,-10); stroke(-3,5,-9,10);
    }else if(k==='multiwire'){
      stroke(-16,0,16,0);
      stroke(-4,-7,4,7); stroke(0,-7,8,7);
    }else if(k==='vcobox'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      const [cx,cy]=hub();
      ringAt(cx, cy, sc(8));
      stroke(-4,0,-2,-3); stroke(-2,-3,0,0); stroke(0,0,2,3); stroke(2,3,4,0);
    }else if(k==='lowpassi'){
      stroke(-18,-12,18,-12); stroke(18,-12,18,12); stroke(18,12,-18,12); stroke(-18,12,-18,-12);
      stroke(-12,-4,0,-4); stroke(0,-4,0,6); stroke(0,6,12,6);
      stroke(-12,8,12,-8);
    }else if(k==='baretline'){
      stroke(-14,-8,14,-8); stroke(14,-8,14,8); stroke(14,8,-14,8); stroke(-14,8,-14,-8);
      stroke(-10,-3,10,-3); stroke(-10,3,10,3);
    }else if(k==='ncpb'||k==='nopbc'||k==='cncs'){
      stroke(-12,0,-5,0); stroke(5,0,12,0);
      if(k==='nopbc') stroke(-5,0,5,0);
      else if(k==='cncs'){
        stroke(-5,-4,-5,4); stroke(5,-4,5,4); stroke(-5,-3,5,-3);
        stroke(0,-10,0,-3);
        stroke(10,-14,10,-6); stroke(10,-6,7,-9); stroke(10,-6,13,-9);
      }else stroke(-5,0,6,-8);
      if(k==='ncpb'||k==='nopbc'){ stroke(0,-9,0,-2); stroke(-5,-9,5,-9); }
    }else if(k==='squarepole'||k==='osquarepole'){
      stroke(-5,-5,5,-5); stroke(5,-5,5,5); stroke(5,5,-5,5); stroke(-5,5,-5,-5);
      if(k==='squarepole'){ const [cx,cy]=hub(); fill(cx-3,cy-3,cx+3,cy+3); }
    }else if(k==='odiamondpole'){
      stroke(0,-7,7,0); stroke(7,0,0,7); stroke(0,7,-7,0); stroke(-7,0,0,-7);
    }else if(k==='iecplugl'){
      stroke(8,-6,-4,-6); stroke(8,6,-4,6); stroke(-4,-6,-10,0); stroke(-4,6,-10,0);
      stroke(8,-6,8,6);
    }else if(k==='iecsocketr'){
      stroke(8,-7,-2,-7); stroke(8,7,-2,7); stroke(8,-7,8,7);
      stroke(-2,-7,-8,-3); stroke(-2,7,-8,3); stroke(-8,-3,-8,3);
    }else if(k==='eusurge'){
      stroke(-12,-6,12,-6); stroke(12,-6,12,6); stroke(12,6,-12,6); stroke(-12,6,-12,-6);
      stroke(-6,0,-2,0); stroke(2,0,6,0); stroke(-2,-4,-2,4); stroke(2,-4,2,4);
    }else if(k==='amsurge'){
      ringStroke();
      stroke(-8,-6,-2,0); stroke(-8,6,-2,0); stroke(8,-6,2,0); stroke(8,6,2,0);
    }else if(k==='bmultiwire'||k==='tmultiwire'){
      stroke(-16,-4,16,-4); stroke(-16,4,16,4);
      if(k==='tmultiwire') stroke(-16,0,16,0);
      stroke(-3,-8,3,8); stroke(1,-8,7,8);
      if(k==='tmultiwire') stroke(-7,-8,-1,8);
    }else if(k==='iecsocketl'){
      stroke(-8,-9,-8,9); stroke(-8,-9,6,-9); stroke(-8,9,6,9);
      stroke(6,-9,6,-4); stroke(6,4,6,9);
      stroke(6,-4,10,-4); stroke(6,4,10,4);
    }else if(k==='iecplugr'){
      stroke(-8,-6,4,-6); stroke(-8,6,4,6); stroke(4,-6,10,0); stroke(4,6,10,0);
      stroke(-8,-6,-8,6);
    }else if(k==='onos'||k==='cnos'||k==='ncpbo'){
      stroke(-12,0,-5,0); stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      ringAt(x0,y0,2); ringAt(x1,y1,2);
      if(k==='cnos'){ stroke(-5,0,5,0); stroke(9,-12,9,-4); stroke(9,-4,6,-7); stroke(9,-4,12,-7); }
      else stroke(-5,0,6,-8);
      if(k==='onos'){ stroke(9,-12,9,-4); stroke(9,-4,6,-7); stroke(9,-4,12,-7); }
      if(k==='ncpbo'){ stroke(0,-9,0,-4); stroke(-5,-9,5,-9); stroke(-5,-2,-5,2); }
    }else if(k==='ccsw'){
      stroke(-12,0,-7,0); stroke(7,0,12,0);
      const diamond=(cx,cy)=>{ stroke(cx-3,cy,cx,cy-3); stroke(cx,cy-3,cx+3,cy); stroke(cx+3,cy,cx,cy+3); stroke(cx,cy+3,cx-3,cy); };
      diamond(-5,0); diamond(5,0);
      stroke(-2,0,2,0);
    }else if(k==='rmeter'){
      ringStroke();
      text(...point(0,1), 14, 'M');
    }else if(k==='cvsourcesin'||k==='cisourcesin'){
      ringStroke();
      stroke(-8,0,-4,-5); stroke(-4,-5,0,0); stroke(0,0,4,5); stroke(4,5,8,0);
      stroke(-11,-11,11,11);
      if(k==='cisourcesin'){ stroke(2,-8,8,-8); stroke(8,-8,4,-10); stroke(8,-8,4,-6); }
    }else if(k==='ecsource'){
      stroke(0,-14,14,0); stroke(14,0,0,14); stroke(0,14,-14,0); stroke(-14,0,0,-14);
    }else if(k==='highpassi'||k==='bandpassi'){
      stroke(-16,-12,16,-12); stroke(16,-12,16,12); stroke(16,12,-16,12); stroke(-16,12,-16,-12);
      if(k==='highpassi'){ stroke(-12,6,-2,6); stroke(-2,6,-2,-6); stroke(-2,-6,12,-6); }
      else { stroke(-12,6,-6,6); stroke(-6,6,-6,-6); stroke(-6,-6,6,-6); stroke(6,-6,6,6); stroke(6,6,12,6); }
      stroke(-12,8,12,-8);
    }else if(k==='inputarrow'){
      stroke(-16,0,4,0); stroke(4,0,-2,-6); stroke(4,0,-2,6);
    }else if(k==='cosw'||k==='ccgsw'||k==='cogsw'){
      stroke(-12,0,-7,0); stroke(7,0,12,0);
      const diamond=(cx,cy)=>{ stroke(cx-3,cy,cx,cy-3); stroke(cx,cy-3,cx+3,cy); stroke(cx+3,cy,cx,cy+3); stroke(cx,cy+3,cx-3,cy); };
      diamond(-5,0); diamond(5,0);
      if(k==='ccgsw'){ stroke(-5,0,5,0); stroke(10,-12,10,-4); stroke(10,-4,7,-7); stroke(10,-4,13,-7); }
      else stroke(-5,0,6,-8);
      if(k==='cogsw'){ stroke(10,-12,10,-4); stroke(10,-4,7,-7); stroke(10,-4,13,-7); }
    }else if(k==='vsourcec'||k==='isourcec'){
      ringStroke();
      if(k==='vsourcec'){
        text(...point(-4,1), 12, '+');
        text(...point(5,1), 12, '-');
      }else{
        stroke(-8,0,6,0); stroke(6,0,1,-4); stroke(6,0,1,4);
      }
    }else if(k==='cvsourceam'||k==='cisourceam'){
      stroke(0,-14,14,0); stroke(14,0,0,14); stroke(0,14,-14,0); stroke(-14,0,0,-14);
      stroke(-11,-11,11,11);
      if(k==='cvsourceam'){ stroke(-5,-2,-5,2); stroke(-7,0,-3,0); stroke(4,-3,4,3); }
      else { stroke(-6,0,5,0); stroke(5,0,1,-3); stroke(5,0,1,3); }
    }else if(k==='sparksgas'){
      ringStroke();
      stroke(-10,0,-4,0); stroke(10,0,4,0);
      stroke(-4,-7,-4,7); stroke(4,-7,4,7);
      const [dx,dy]=point(0,-9);
      fill(dx-2,dy-2,dx+2,dy+2);
    }else if(k==='sparkcircle'){
      ringStroke();
      stroke(-10,0,-4,0); stroke(10,0,4,0);
      stroke(-4,-7,-4,7); stroke(4,-7,4,7);
    }else if(k==='cvsourcec'||k==='cisourcec'){
      ringStroke();
      stroke(-8,-8,8,8);
      if(k==='cvsourcec'){
        text(...point(-5,2), 12, '+');
        text(...point(6,-2), 12, '-');
      }else{
        stroke(-7,1,5,-3); stroke(5,-3,1,-6); stroke(5,-3,7,1);
      }
    }else if(k==='iamp'){
      stroke(-16,-10,-16,10); stroke(-16,-10,12,0); stroke(-16,10,12,0);
      stroke(-12,-3,-9,0); stroke(-12,3,-9,0); stroke(-10,-5,-10,5);
      text(...point(-8,-4), 8, '+'); text(...point(-8,6), 8, '-');
    }else{
      for(const q of [-6,6]) stroke(-16,q,16,q);
      for(const p of [-16,16]) stroke(p,-6,p,6);
    }
    const hitsLabel=(lx,ly,lw)=>bodies.some(b=>Math.abs(lx-b.lx)<(lw+b.lw)/2+6 && Math.abs(ly-b.ly)<16);
    if(vertical){
      const gap=(k==='pot'||k==='rheostat'||k==='esource'||k==='gsource'||k==='hsource'||k==='fsource')?84:68;
      let lx=a<80?Math.min(a+40, 340):a>300?Math.max(28, a-gap):a-gap;
      if(hitsLabel(lx, mid, 40)){
        const alt=lx<a?Math.min(372, a+gap):Math.max(28, a-gap);
        if(!hitsLabel(alt, mid, 40)) lx=alt;
      }
      text(lx, mid, 40, part.label);
      bodies.push({x1:a-18, y1:mid-18, x2:a+18, y2:mid+18, lx, ly:mid, lw:36});
    }else{
      const lw=Math.min(108, Math.max(40, part.label.length*8));
      const lift=(k==='C'||k==='cvar'||k==='cpol'||k==='ccute'||k==='ccurve'||k==='capsense')?36:34;
      let labelY=b-sc(lift)-(part.volt||part.curr?16:0);
      if(hitsLabel(mid, labelY, lw)) labelY-=18;
      text(mid, labelY, lw, part.label);
      bodies.push({x1:Math.min(a,c), y1:b-16, x2:Math.max(a,c), y2:b+16, lx:mid, ly:labelY, lw});
    }
    if(part.volt){
      if(vertical) text(a+34, mid-18, 32, part.volt);
      else {
        text(mid-34, b-sc(22), 36, part.volt);
        line(mid-46, b-sc(12), mid-18, b-sc(12));
        line(mid-18, b-sc(12), mid-23, b-sc(15));
        line(mid-18, b-sc(12), mid-23, b-sc(9));
      }
    }
    if(part.curr){
      if(vertical) text(a+34, mid+18, 32, part.curr);
      else {
        text(mid+34, b-sc(22), 36, part.curr);
        line(mid+18, b-sc(12), mid+46, b-sc(12));
        line(mid+46, b-sc(12), mid+41, b-sc(15));
        line(mid+46, b-sc(12), mid+41, b-sc(9));
      }
    }
  }

  function groundAt(x,y,kind){
    if(kind==='sgnd'){
      line(x,y,x,y+8); line(x-10,y+8,x+10,y+8);
      line(x-10,y+8,x,y+16); line(x+10,y+8,x,y+16);
    }else if(kind==='pgnd'){
      line(x,y,x,y+10);
      line(x-10,y+10,x-7,y+3); line(x-7,y+3,x,y); line(x,y,x+7,y+3); line(x+7,y+3,x+10,y+10);
      line(x+10,y+10,x+7,y+17); line(x+7,y+17,x,y+20); line(x,y+20,x-7,y+17); line(x-7,y+17,x-10,y+10);
      line(x-12,y+22,x+12,y+22); line(x-8,y+26,x+8,y+26); line(x-4,y+30,x+4,y+30);
    }else if(kind==='cgnd'){
      line(x,y,x,y+8); line(x-10,y+8,x+10,y+8);
      line(x-8,y+8,x-12,y+15); line(x,y+8,x-4,y+15); line(x+8,y+8,x+4,y+15);
    }else if(kind==='tgnd'){
      line(x-14,y,x+14,y); line(x-14,y+2,x+14,y+2);
    }else if(kind==='tlgnd'){
      line(x-12,y,x+12,y); line(x-8,y+4,x+8,y+4); line(x-4,y+8,x+4,y+8);
    }else if(kind==='rgnd'){
      line(x,y,x,y+10); line(x-14,y+10,x+14,y+10); line(x-14,y+12,x+14,y+12);
    }else if(kind==='egnd'||kind==='egnd2'){
      line(x,y,x,y+10); line(x-14,y+10,x+14,y+10); line(x-14,y+12,x+14,y+12);
      if(kind==='egnd'){
        line(x-14,y+20,x-8,y+12); line(x-8,y+20,x-2,y+12); line(x-2,y+20,x+4,y+12); line(x+4,y+20,x+10,y+12);
      }else{
        line(x-14,y+20,x-6,y+12); line(x-6,y+20,x+2,y+12); line(x+2,y+20,x+10,y+12);
      }
    }else if(kind==='ngnd'){
      line(x,y,x,y+10);
      line(x-12,y+10,x+12,y+10); line(x-8,y+14,x+8,y+14); line(x-4,y+18,x+4,y+18);
      line(x-14,y+18,x-10,y+8); line(x-10,y+8,x,y+4); line(x,y+4,x+10,y+8); line(x+10,y+8,x+14,y+18);
    }else {
      line(x,y,x,y+8);
      line(x-12,y+8,x+12,y+8); line(x-8,y+12,x+8,y+12); line(x-4,y+16,x+4,y+16);
    }
    bodies.push({x1:x-16, y1:y, x2:x+16, y2:y+32, lx:x, ly:y+16, lw:8});
  }
  function supplyAt(x,y,name){
    const up=/^(VCC|VDD)$/i.test(name);
    if(up){
      const tip=Math.max(16,y-18);
      line(x,y,x,tip+7);
      line(x-6,tip+7,x,tip); line(x+6,tip+7,x,tip);
      text(x, Math.max(12, tip-12), 36, name.toUpperCase());
      bodies.push({x1:x-16, y1:tip-22, x2:x+16, y2:y, lx:x, ly:Math.max(12, tip-12), lw:36});
    }else{
      const tip=y+18;
      line(x,y,x,tip-7);
      line(x-6,tip-7,x,tip); line(x+6,tip-7,x,tip);
      text(x, tip+16, 36, name.toUpperCase());
      bodies.push({x1:x-16, y1:y, x2:x+16, y2:tip+24, lx:x, ly:tip+16, lw:36});
    }
  }

  function isTerm(name){ return GROUND.test(name)||SUPPLY.test(name); }

  function placeDevices(list){
    for(const item of list){
      if(!item.part) continue;
      if(item.x>W-12||item.y>1900) fail('Place coordinates outside the canvas');
      device(item.part, item.x, item.y);
    }
  }

  let rowY=56;
  function ownerOf(name){
    return [...places, ...subs.flatMap(s=>s.items)].find(it=>it.part && name.startsWith((it.part.id||'')+'.'));
  }
  function outward(pin){
    const owner=ownerOf(pin.name);
    if(!owner) return {x:pin.x, y:pin.y, side:true};
    const side=Math.abs(pin.x-owner.x)>=Math.abs(pin.y-owner.y);
    if(side) return {x:clip(pin.x+(pin.x<owner.x?-16:16), 12, W-12), y:pin.y, side:true};
    return {x:pin.x, y:clip(pin.y+(pin.y<owner.y?-16:16), 12, 1900), side:false};
  }
  function joinPins(a, b){
    let x1=a.x, y1=a.y, x2=b.x, y2=b.y;
    let side=true;
    if(a.pin){
      const step=outward(a);
      if(step.x!==a.x || step.y!==a.y) line(a.x, a.y, step.x, step.y);
      x1=step.x; y1=step.y; side=step.side;
    }
    if(b.pin){
      const step=outward(b);
      if(step.x!==b.x || step.y!==b.y) line(b.x, b.y, step.x, step.y);
      x2=step.x; y2=step.y;
      if(!a.pin) side=step.side;
    }
    if(x1===x2 || y1===y2) line(x1, y1, x2, y2);
    else if(side){ line(x1, y1, x1, y2); line(x1, y2, x2, y2); }
    else { line(x1, y1, x2, y1); line(x2, y1, x2, y2); }
  }

  function layoutPath(path, index){
    const nodes=path.nodes;
    const pts=nodes.map(name=>{
      if(isTerm(name)) return {name, term:true};
      if(name.includes('.')){
        const n0=known(name);
        if(!n0) fail('Unknown pin '+name+'. Place the device first');
        return {name, x:n0.x, y:n0.y, pin:true};
      }
      const n0=known(name);
      return n0?{name,x:n0.x,y:n0.y}:{name};
    });

    const knownPts=pts.filter(p=>p.x!=null);
    if(!knownPts.length){
      const y=rowY;
      const count=pts.length;
      pts.forEach((p,i)=>{
        const step=count<=1?0:count===2?240:Math.min(96, Math.floor(320/Math.max(1,count-1)));
        p.x=count===1?188:Math.round(48+step*i);
        p.y=y;
        if(p.term) terminals.push({name:p.name,x:p.x,y:p.y+(GROUND.test(p.name)||/^(VEE|VSS)$/i.test(p.name)?0:0)});
        else setNet(p.name,p.x,p.y);
      });
      // If the path ends in a terminal, drop that end vertically.
      if(pts.at(-1).term && pts.length>=2){
        const prev=pts.at(-2);
        const end=pts.at(-1);
        const down=GROUND.test(end.name)||/^(VEE|VSS)$/i.test(end.name);
        end.x=prev.x; end.y=prev.y+(down?88:-48);
        terminals.at(-1).x=end.x; terminals.at(-1).y=end.y;
      }
      rowY+=120;
    }else{
      // Anchor on the first known point and grow away from it.
      let anchor=pts.findIndex(p=>p.x!=null);
      for(let i=anchor+1;i<pts.length;i++){
        if(pts[i].x!=null) continue;
        const prev=pts[i-1];
        const pin=prev.pin?known(prev.name):null;
        let dx=64, dy=0;
        if(prev.pin){
          const px=prev.x, py=prev.y;
          const owner=[...places, ...subs.flatMap(s=>s.items)].find(it=>it.part && prev.name.startsWith((it.part.id||'')+'.'));
          if(owner){
            if(Math.abs(px-owner.x)>=Math.abs(py-owner.y)){
              dx=px<owner.x?-64:64; dy=0;
            }else{
              dx=0; dy=py<owner.y?-52:52;
            }
          }
          if(prev.y+dy<32) dy=32-prev.y;
          if(prev.x+dx<28) dx=28-prev.x;
          if(prev.x+dx>384) dx=384-prev.x;
        }
        if(pts[i].term){
          dx=0; dy=(GROUND.test(pts[i].name)||/^(VEE|VSS)$/i.test(pts[i].name))?88:-48;
        }
        let nx=prev.x+dx, ny=prev.y+dy;
        if(!pts[i].term && !pts[i].pin && nx>360){
          if(prev.x<=368) nx=Math.min(384, Math.max(nx, prev.x+20));
          else { nx=64; ny=prev.y+112; }
        }
        pts[i].x=clip(nx, 28, 384); pts[i].y=Math.max(28, ny);
        if(pts[i].term){
          let guard=0;
          while(guard++<6 && terminals.some(t=>Math.abs(t.x-pts[i].x)<16 && Math.abs(t.y-pts[i].y)<24))
            pts[i].x=clip(pts[i].x+34, 28, 384);
          terminals.push({name:pts[i].name,x:pts[i].x,y:pts[i].y});
        }else setNet(pts[i].name, pts[i].x, pts[i].y);
      }
      for(let i=anchor-1;i>=0;i--){
        if(pts[i].x!=null) continue;
        const next=pts[i+1];
        let dx=-64, dy=0;
        if(next.pin){
          const owner=[...places, ...subs.flatMap(s=>s.items)].find(it=>it.part && next.name.startsWith((it.part.id||'')+'.'));
          if(owner){
            if(Math.abs(next.x-owner.x)>=Math.abs(next.y-owner.y)){
              dx=next.x<owner.x?-64:64; dy=0;
            }else{
              dx=0; dy=next.y<owner.y?-52:52;
            }
          }
        }
        if(pts[i].term){
          dx=0; dy=(GROUND.test(pts[i].name)||/^(VEE|VSS)$/i.test(pts[i].name))?88:-48;
        }
        pts[i].x=clip(next.x+dx, 28, 384); pts[i].y=Math.max(28, next.y+dy);
        if(pts[i].term){
          let guard=0;
          while(guard++<6 && terminals.some(t=>Math.abs(t.x-pts[i].x)<16 && Math.abs(t.y-pts[i].y)<24))
            pts[i].x=clip(pts[i].x+34, 28, 384);
          terminals.push({name:pts[i].name,x:pts[i].x,y:pts[i].y});
        }else setNet(pts[i].name, pts[i].x, pts[i].y);
      }
      // Remaining terminals that were known? terminals only pushed when assigned.
      pts.forEach(p=>{
        if(p.term && p.x!=null && !terminals.some(t=>t.x===p.x && t.y===p.y && t.name===p.name))
          terminals.push({name:p.name,x:p.x,y:p.y});
      });
    }

    for(let i=0;i<path.parts.length;i++){
      const a=pts[i], b=pts[i+1];
      if(a.x==null||b.x==null) fail('Unplaced node '+(a.x==null?a.name:b.name));
      if(!path.parts[i] && (a.pin || b.pin)){
        joinPins(a, b);
      }else if(a.x!==b.x && a.y!==b.y){
        // Orthogonal elbow, then the part on the second leg.
        const mx=b.x, my=a.y;
        wire(a.x,a.y,mx,my);
        bipole(path.parts[i], mx, my, b.x, b.y);
      }else bipole(path.parts[i], a.x, a.y, b.x, b.y);
      if(!a.term && !a.pin && !a.name.includes('.')) fill(a.x-2,a.y-2,a.x+2,a.y+2);
    }
    const last=pts.at(-1);
    if(last && !last.term && !last.pin && !String(last.name).includes('.'))
      fill(last.x-2,last.y-2,last.x+2,last.y+2);
    pts.forEach(p=>{
      if(!p.term && !p.pin && !String(p.name).includes('.'))
        nodeLabels.push({name:p.name, x:p.x, y:p.y});
    });
  }

  function paintNodeLabels(){
    const used=[];
    const seen=[];
    for(const p of nodeLabels){
      if(seen.some(s=>s.name===p.name && Math.abs(s.x-p.x)<28 && Math.abs(s.y-p.y)<28)) continue;
      seen.push(p);
      const spots=[
        [p.x, Math.max(10, p.y-24)],
        [p.x-40, Math.max(10, p.y-18)],
        [p.x+40, Math.max(10, p.y-18)],
        [p.x, p.y+22],
        [p.x-28, p.y+24],
        [p.x+28, p.y+24],
        [p.x-48, p.y+28],
        [p.x+48, p.y+28],
        [p.x, Math.max(10, p.y-40)],
        [p.x-52, Math.max(10, p.y-32)],
        [p.x+52, Math.max(10, p.y-32)],
        [p.x, p.y+40],
        [p.x, p.y+48],
        [p.x, p.y+56],
        [p.x+36, p.y+56],
        [p.x-36, p.y+56]
      ];
      let lx=spots[0][0], ly=spots[0][1], placed=false;
      for(const [cx,cy] of spots){
        const crowded=used.some(u=>Math.abs(u.x-cx)<42 && Math.abs(u.y-cy)<28);
        const onWire=upright.some(v=>Math.abs(v.x-cx)<16 && cy>v.y1-8 && cy<v.y2+8)
          || flat.some(h=>Math.abs(h.y-cy)<18 && cx>h.x1-18 && cx<h.x2+18);
        const onBody=bodies.some(b=>{
          const hitBody=cx+30>b.x1 && cx-30<b.x2 && cy+12>b.y1 && cy-12<b.y2;
          const hitLabel=Math.abs(cx-b.lx)<(b.lw/2+18) && Math.abs(cy-b.ly)<14;
          return hitBody || hitLabel;
        });
        if(!crowded && !onWire && !onBody){
          lx=cx; ly=cy; placed=true; break;
        }
      }
      if(!placed){
        lx=p.x+36; ly=p.y+24;
        if(bodies.some(b=>Math.abs(lx-b.lx)<(b.lw/2+18) && Math.abs(ly-b.ly)<16)){
          lx=p.x-36; ly=p.y+24;
        }
      }
      if(lx<20) lx=20;
      if(lx>380) lx=380;
      text(lx, ly, 40, p.name);
      used.push({x:lx, y:ly});
    }
    nodeLabels.length=0;
  }

  placeDevices(places);
  paths.forEach((path,i)=>layoutPath(path,i));
  for(const group of subs){
    const start=d.length;
    const savedNets=new Map(nets);
    nets.clear();
    placeDevices(group.items);
    group.items.filter(it=>it.nodes).forEach((path,i)=>layoutPath(path,i));
    const xs=[], ys=[];
    for(let i=start;i<d.length;i++){
      const it=d[i];
      if(it[0]==='text'){ xs.push(it[1]-it[3]/2, it[1]+it[3]/2); ys.push(it[2]-6, it[2]+6); }
      else if(it[0]==='fill' || it[0]==='box'){ xs.push(it[1], it[3]); ys.push(it[2], it[4]); }
      else { xs.push(it[1], it[3]); ys.push(it[2], it[4]); }
    }
    if(xs.length){
      const x1=Math.max(4, Math.min(...xs)-12), y1=Math.max(4, Math.min(...ys)-28);
      const x2=Math.min(W-4, Math.max(...xs)+12), y2=Math.min(1980, Math.max(...ys)+12);
      d.splice(start, 0, ['box', X(x1), Y(y1), X(x2), Y(y2)]);
      text(x1+28, y1+12, 52, group.name);
    }
    for(const [name, net] of savedNets) if(!nets.has(name)) nets.set(name, net);
  }
  for(const b of buses){
    const a=nets.get(b.from), c=nets.get(b.to);
    if(!a||!c) fail('Bus endpoints must be known nodes');
    line(a.x,a.y,c.x,c.y); line(a.x,a.y+3,c.x,c.y+3);
    const mx=Math.round((a.x+c.x)/2), my=Math.round((a.y+c.y)/2);
    line(mx-4,my-6,mx+4,my+6); text(mx, my-22, 48, b.name+'/'+b.width);
  }
  for(const c of crosses){
    const hit=flat.filter(h=>Math.abs(h.y-c.y)<=28 && c.x>=h.x1-8 && c.x<=h.x2+8)
      .sort((p,q)=>Math.abs(p.y-c.y)-Math.abs(q.y-c.y))[0];
    if(hit){
      c.y=Math.round(hit.y);
      const open=x=>x>=hit.x1+14 && x<=hit.x2-14 &&
        !bodies.some(b=>x>b.x1-6 && x<b.x2+6 && c.y>b.y1-8 && c.y<b.y2+8);
      if(!open(c.x)){
        const left=Math.round(hit.x1+22), right=Math.round(hit.x2-22);
        c.x=c.kind==='plain'?(open(right)?right:left):(open(left)?left:right);
      }
    }
    if(c.kind==='plain'){
      line(c.x-18,c.y,c.x+18,c.y);
      line(c.x,c.y-18,c.x,c.y+18);
    }else{
      line(c.x-18,c.y,c.x-7,c.y);
      line(c.x-7,c.y,c.x-3,c.y-8);
      line(c.x-3,c.y-8,c.x+3,c.y-8);
      line(c.x+3,c.y-8,c.x+7,c.y);
      line(c.x+7,c.y,c.x+18,c.y);
      line(c.x,c.y-18,c.x,c.y-10);
      line(c.x,c.y+3,c.x,c.y+18);
    }
  }
  for(const t of terminals){
    if(GROUND.test(t.name)) groundAt(t.x, t.y, t.name.toLowerCase());
    else supplyAt(t.x, t.y, t.name);
  }
  paintNodeLabels();
  if(!d.length) fail('Circuit produced no drawing');
  let H=64;
  for(const it of d){
    H=Math.max(H, it[2]+18);
    if(it[0]!=='text') H=Math.max(H, it[4]+18);
  }
  H=clip(H,64,2000);
  for(const it of d){
    if(it[2]>H) it[2]=H;
    if(it[0]!=='text' && it[4]>H) it[4]=H;
  }
  return [n.heading(heading(locale,reference,title)), n.drawing(W,H,d)];
}

export default {
  circuit:{
    label:'Circuit',counter:'circuit',document:true,
    parse(input,n){
      let {title,body,form}=input;
      const raw=form==='line'?title:body;
      if(looksExtended(raw||'')) return extendedParse(input,n);
      try{ return legacyParse(input,n); }
      catch(err){
        if(/Expected R1 10k/.test(err.message)){
          try{ return extendedParse(input,n); }
          catch(next){ throw /Unknown component|Unknown pin|Place |subcircuit|Bus |canvas|Label /.test(next.message)?next:err; }
        }
        throw err;
      }
    }
  }
};
