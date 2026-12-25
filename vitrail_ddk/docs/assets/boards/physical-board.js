/* SPDX-License-Identifier: MIT
 * Original interpretive illustration. Geometry is approximate; decorative pads,
 * contacts and traces are not measured locations or a verified electrical net.
 */
'use strict';
const atlasPhysical = (() => {
  const views = {
    main: {
      title:'Main PCB · component side', size:[1120,760],
      outline:'M90 115 Q90 99 110 99 L1065 99 Q1084 99 1084 119 L1098 685 L310 685 Q289 685 289 707 L289 747 L55 747 L55 655 L70 655 L70 538 L54 538 L54 430 L70 430 L70 357 L87 348 L87 215 L67 215 L67 193 L90 182 Z',
      cut:'M530 368 Q521 363 517 374 L517 424 Q517 439 532 441 L532 455 Q547 459 547 474 L547 555 Q547 570 562 570 L804 570 Q820 570 820 553 L855 553 L855 416 Q855 403 841 403 L797 403 Q783 403 783 388 L783 380 L731 380 Q713 380 713 398 L681 398 Q671 398 670 382 L633 382 Q624 382 624 398 L591 398 Q579 398 579 379 L579 368 Z',
      areas:[
        ['socket','Processor/memory module socket',665,242,354,115,'The central long socket is the documented removable processor/memory module interface. Contacts are illustrative; this is not a pin map.','board-comparison/','module'],
        ['cutout','Central board cutout',682,475,310,180,'The opening is a distinctive mechanical feature of this board. It contains no inferred electrical component or net.','board-comparison/'],
        ['rtc','RTC coin cell and lead',598,75,110,92,'The separate coin cell and cabled connector provide the documented RTC backup supply, not the main pack. Cable geometry is illustrative.','board-comparison/'],
        ['edge','External connector cluster',89,480,83,275,'Edge connectors are visible. Specific pin assignments, connector model and board routes are not measured here.','platform-poulsbo/'],
        ['expansion','Shielded left-side connector',112,260,116,133,'The shielded connector body and contact opening are visible. Exact function and contacts are not established from appearance.','board-comparison/'],
        ['pack','Main pack-side connector zone',647,692,135,64,'The lower-edge contact block is depicted as a visible zone; the main battery is a removable separate assembly. No polarity, signal, contact count or voltage is assigned.','board-comparison/'],
        ['support','Right-side controller packages',956,360,165,262,'The main board carries support circuitry. Package identities and internal connections cannot be established from this illustration.','platform-poulsbo/'],
        ['flex','Upper cable connectors',459,153,330,64,'Board cable-connector regions are visible. Exact signal assignment requires official documentation or measurement. The functional PATA and display interfaces are separately documented.','platform-poulsbo/'],
        ['aux','Lower-left connector and support region',213,654,174,147,'The board has a distinct lower-left extension. Physical packages are not identified by markings; no routing claim is made.','platform-poulsbo/']
      ],
      holes:[[106,116,16],[680,145,17],[987,119,17],[75,403,16],[476,382,17],[1037,343,17],[132,660,16],[525,666,17],[1012,626,15],[307,290,12],[436,290,12],[304,414,12],[433,414,12],[436,484,12],[433,611,12],[533,561,12],[842,562,12]]
    },
    module:{
      title:'Removable processor/memory module · component side',size:[770,770],
      outline:'M78 87 Q78 67 99 67 L670 67 Q692 67 692 88 L692 486 Q671 486 671 506 Q671 525 692 525 L692 676 Q692 695 672 695 L97 695 Q78 695 78 676 L78 526 Q100 526 100 506 Q100 486 78 486 Z',
      areas:[
        ['memory-a','Memory package region 1',169,273,104,144,'One of four visible memory-package regions; exact device marking, bank and rank assignment are unverified.','memory-formats/'],
        ['memory-b','Memory package region 2',310,273,104,144,'DDR2 is a shared system resource on Menlow. Physical per-chip organization and signal routes are not mapped.','platform-poulsbo/'],
        ['memory-c','Memory package region 3',451,273,104,144,'The third visible package region. Capacity and timing must not be inferred from this drawing alone.','memory-formats/'],
        ['memory-d','Memory package region 4',592,273,104,144,'Fourth visible memory package region. No individual rank or channel assignment is asserted.','platform-poulsbo/'],
        ['package-a','Intel Poulsbo US15W · left package',310,485,215,203,'The owner identifies the larger package on the left as Intel Poulsbo (US15W SCH). It contains the memory controller and integrated SGX535 graphics, MSVDX video and display blocks. Identification is owner-reported, not an independent read of package markings.','platform-poulsbo/'],
        ['package-b','Intel Atom · right package',558,477,145,161,'The owner identifies the smaller package on the right as the Intel Atom CPU. It executes host instructions and communicates with US15W. The exact processor marking/stepping and board routing are not independently verified.','platform-poulsbo/'],
        ['edge','Gold module edge fingers',385,676,570,39,'A removable module connects to the main PCB. Contact count and grouping are illustrative, not a measured mechanical connector standard or pinout.','board-comparison/','main'],
        ['support','Top support circuitry',385,136,486,106,'Power and signal support packages are visually distinguishable, but individual component identities, rails and values are unknown.','platform-poulsbo/']
      ],holes:[[101,90,19],[667,90,19],[101,647,13],[669,647,13]]
    }
  };
  const ns='http://www.w3.org/2000/svg';
  function E(tag,attrs={},txt=''){
    const el=document.createElementNS(ns,tag);
    for(const [k,v] of Object.entries(attrs))el.setAttribute(k,v);
    if(txt)el.textContent=txt;
    return el;
  }
  function R(p,x,y,w,h,fill,stroke='none',rx=1){const q=E('rect',{x,y,width:w,height:h,fill,stroke,rx});p.append(q);return q;}
  function P(p,d,stroke,width=1,fill='none',extra={}){p.append(E('path',{d,fill,stroke,'stroke-width':width,...extra}));}
  function C(p,cx,cy,r,fill,stroke='none',sw=1){p.append(E('circle',{cx,cy,r,fill,stroke,'stroke-width':sw}));}
  function T(p,x,y,txt,opt={}){p.append(E('text',{x,y,fill:'#c6dce7','font-size':12,'font-family':'ui-monospace,monospace',...opt},txt));}
  const grad=(id,stops)=>{const g=E('linearGradient',{id,x1:'0%',y1:'0%',x2:'100%',y2:'100%'});for(const [offset,color]of stops)g.append(E('stop',{offset,'stop-color':color}));return g;};
  function defs(s,d){
    const g=E('defs');
    g.append(grad('pcb',[[0,'#213f70'],[.22,'#254c83'],[.44,'#183e74'],[.68,'#133561'],[1,'#0e284c']]),grad('metal',[[0,'#e4e4e4'],[.2,'#878c90'],[.45,'#c9cdd0'],[.65,'#676e73'],[1,'#d6dce0']]),grad('die',[[0,'#ced1be'],[.22,'#aab2a4'],[.53,'#858d83'],[.7,'#b3b9ac'],[1,'#606e6a']]),grad('chip',[[0,'#30343a'],[.5,'#10191d'],[1,'#252c31']]),grad('gold',[[0,'#fae5a3'],[.28,'#d2a653'],[.5,'#efc575'],[.8,'#a97536'],[1,'#d2a353']]),grad('laminate',[[0,'#426345'],[.18,'#284a37'],[.5,'#1c422c'],[1,'#112d20']]),grad('ceramic',[[0,'#cbbaa0'],[.25,'#8c725a'],[.65,'#7a6249'],[1,'#bea992']]),grad('solder',[[0,'#f4f6ef'],[.2,'#acb4b0'],[.5,'#616b69'],[.72,'#d8d9cd'],[1,'#899190']]));
    const cp=E('clipPath',{id:'board-clip'});cp.append(E('path',{d:d.outline+' '+(d.cut||''),'fill-rule':'evenodd','clip-rule':'evenodd'}));g.append(cp);
    const dot=E('pattern',{id:'grid',width:20,height:20,patternUnits:'userSpaceOnUse'});C(dot,1,1,.65,'#365166');g.append(dot);
    s.append(g);
  }
  function silk(p,x,y,w,h){
     // White component outlines evoke silkscreen; no real reference designators are asserted.
     P(p,'M'+(x+10)+' '+y+' H'+(x+w)+' V'+(y+h-10)+' M'+(x+w-10)+' '+(y+h)+' H'+x+' V'+(y+10),'#bacadd',.95);
     P(p,'M'+x+' '+(y+5)+' L'+(x+5)+' '+y,'#d0d7da',1.1);
   }
   function via(p,x,y,r=1.7){
     C(p,x,y,r+0.9,'#112638');C(p,x,y,r,'#ccaa72','#d0c4a0',.4);C(p,x,y,r*.52,'#1c2834');
   }
   function ic(p,x,y,w,h,{pins=true,die=false,mark=true}={}){
    silk(p,x-7,y-7,w+14,h+14);
    R(p,x+2,y+4,w+4,h+4,'#0b1e2d','none',3);
    R(p,x-3,y-3,w+6,h+6,'#162e37','#7797a0',3);
    if(pins){for(let i=5;i<w-3;i+=5){R(p,x+i,y-6,2.8,7,'url(#metal)');R(p,x+i,y+h-1,2.8,7,'url(#metal)');}for(let i=5;i<h-3;i+=5){R(p,x-6,y+i,7,2.8,'url(#metal)');R(p,x+w-1,y+i,7,2.8,'url(#metal)');}}
    R(p,x,y,w,h,die?'url(#laminate)':'url(#chip)','#26373c',3);
    if(die){
      // Draw an organic substrate, exposed silicon, bevel and bond-side details.
      R(p,x+7,y+7,w-14,h-14,'url(#laminate)','#7a8a5c',1);
      let dx=x+w*.24,dy=y+h*.2,dw=w*.52,dh=h*.58;
      R(p,dx-3,dy+1,dw+6,dh+6,'#11241d','#456e52',4);
      R(p,dx,dy,dw,dh,'url(#die)','#bdc3ad',3);
      P(p,'M'+(dx+3)+' '+(dy+dh-3)+' V'+(dy+3)+' H'+(dx+dw-3),'#d5dbcd',1.4);
      P(p,'M'+(dx+3)+' '+(dy+dh-3)+' H'+(dx+dw-3)+' V'+(dy+3),'#535c55',1.7);
      for(let i=15;i<w-15;i+=6){R(p,x+i,y+12,3.3,6.5,'url(#gold)');R(p,x+i,y+h-17,3.3,6.5,'url(#gold)');}
      for(let i=22;i<h-18;i+=7){R(p,x+12,y+i,6.5,3.2,'url(#gold)');R(p,x+w-18,y+i,6.5,3.2,'url(#gold)');}
      P(p,'M'+(x+10)+' '+(y+h-10)+' V'+(y+10)+' H'+(x+w*.60),'#ccb17c',1.4);
      for(let i=0;i<9;i++)via(p,x+w*.71+i*3.4,y+23,1.15);
    }
    else{
      P(p,'M'+(x+3)+' '+(y+h-3)+' V'+(y+3)+' H'+(x+w-3),'#65737b',.8);
      C(p,x+8,y+8,2.1,'#65737b');
      if(mark){for(let j=0;j<3;j++)R(p,x+w*.25,y+h*.35+j*7,w*(.43-j*.075),1.3,'#626a6c','none');}
    }
  }
  function connector(p,x,y,w,h,kind='flex'){
    R(p,x-3,y-3,w+6,h+6,'#11232e','#83939b',2);
    R(p,x,y,w,h,kind==='socket'?'#e5dfc1':kind==='metal'?'url(#metal)':'#e4dfc6','#767c74',2);
    if(kind==='metal'){R(p,x+w*.14,y+h*.14,w*.72,h*.72,'#b5b1a0','#68777b',3);R(p,x+w*.48,y+h*.25,w*.28,h*.5,'#302d23','#82775e',3);}
    else{const upright=h>w;R(p,x+5,y+5,w-10,h-10,'#171d22','#525b5d',1);if(upright){for(let i=7;i<h-7;i+=4)R(p,x+w*.4,y+i,w*.42,2.2,'url(#gold)');}else {for(let i=8;i<w-8;i+=4)R(p,x+i,y+h*.4,2.2,h*.42,'url(#gold)');}}
    if(kind==='socket'){R(p,x-7,y+8,12,h-8,'#d9d9c0','#8b8c82',2);R(p,x+w-5,y+8,12,h-8,'#d9d9c0','#8b8c82',2);}
  }
  let seed=17;function rand(){seed=(seed*1664525+1013904223)>>>0;return seed/4294967296;}
  function passives(p,x,y,w,h,n){
    for(let i=0;i<n;i++){
      const xx=x+rand()*w,yy=y+rand()*h,ww=3+rand()*8,hh=2+rand()*5;
      // Metal pads, two solder joints and ceramic/resistive body.
      R(p,xx+.3,yy+.8,ww+3,hh+1.5,'#091e34','none',.5);
      R(p,xx-1.8,yy-.35,2.8,hh+.7,'url(#solder)','none',.8);
      R(p,xx+ww-.6,yy-.35,2.7,hh+.7,'url(#solder)','none',.8);
      R(p,xx,yy,ww,hh,rand()>.55?'url(#ceramic)':'url(#chip)','#677275',.6);
      P(p,'M'+(xx+1)+' '+(yy+.8)+' H'+(xx+ww-1),'#b3b2a5',.4);
      if(i%3===0)via(p,xx+ww+4,yy+hh+3,1.25);
    }
  }
  function traces(p,paths){for(const [d,n=5]of paths){for(let i=0;i<n;i++){const q=E('path',{d,fill:'none',stroke:i%2?'#4b7890':'#5e8c9e','stroke-width':.95,opacity:.48,transform:'translate('+i*4+' '+i*3+')'});p.append(q);}}}
  function base(s,d){
    const path=d.outline+' '+(d.cut||'');
    P(s,path,'#122431',10,'#061018',{'fill-rule':'evenodd',transform:'translate(0 4)'});
    P(s,path,'#709aa8',2.5,'url(#pcb)',{'fill-rule':'evenodd'});
    const decor=E('g',{'clip-path':'url(#board-clip)','aria-hidden':true});s.append(decor);
    // Fine mask-grain texture and blind decorative via groups: not observed/surveyed nets.
    for(let i=0;i<900;i++){const x=rand()*d.size[0],y=rand()*d.size[1];C(decor,x,y,.33+rand()*.52,i%2?'#536d91':'#91a1b7');}
    for(let i=0;i<125;i++){const x=rand()*d.size[0],y=rand()*d.size[1];via(decor,x,y,.6+rand()*.7);}
    return decor;
  }
  function mainArt(s,d,p){
    // Deliberately illustrative copper line texture, not connectivity.
    traces(p,[['M160 135 H298 L384 190 V270 L439 325 H510',9],['M244 574 H388 L483 486 V318 L536 268 H840',8],['M586 202 V315 L622 345 H787 L889 410 V550',9],['M929 121 V179 L985 232 V514 L927 574',7],['M165 316 H252 L316 365 V600 L401 647',8],['M528 606 H812 L883 522 V440',7],['M404 215 V304 L464 359 V471',4]]);
    [[102,135,360,105,95],[176,245,145,166,100],[295,380,180,89,90],[395,480,98,151,80],[295,620,230,44,110],[570,600,300,58,150],[882,128,120,100,85],[886,410,155,217,180],[930,580,145,76,75],[479,105,480,90,105]].forEach(v=>passives(p,...v));
    // Prominent socket and cutout, no identifying sticker or branding.
    connector(p,516,205,335,52,'socket');R(p,520,269,330,65,'#3e5868','#77909b',3);
    for(let i=0;i<42;i++)P(p,'M'+(525+i*7.5)+' 270 v35 l'+(i%2?10:-10)+' 16','#8c9ba0',.8);
    connector(p,301,146,167,29,'flex');connector(p,540,153,132,24,'flex');connector(p,130,196,83,133,'metal');
    connector(p,328,242,34,107,'metal');connector(p,144,509,48,136,'flex');
    ic(p,255,206,48,42);ic(p,247,284,48,44);ic(p,245,337,29,28);ic(p,248,381,31,29);ic(p,141,412,49,46);ic(p,826,137,54,52);ic(p,935,316,79,74);ic(p,991,221,24,28);ic(p,1001,185,29,30);ic(p,577,617,23,25);ic(p,708,624,38,30);ic(p,775,620,29,33);ic(p,870,604,37,43);ic(p,195,679,34,39);ic(p,244,683,35,35);
    connector(p,1038,110,25,72,'flex');connector(p,1042,202,30,139,'flex');connector(p,1049,401,25,81,'flex');connector(p,1049,520,23,65,'flex');connector(p,1060,620,22,43,'flex');
    // Extended copper mounting land and auxiliary unpopulated footprint.
    R(p,990,593,39,81,'url(#gold)','#c99760',12);for(let i=0;i<3;i++){C(p,1009,611+i*22,6,'#233744','#efd0a0',1.5);}
    silk(p,883,542,102,112);for(let i=0;i<18;i++){R(p,880+i*5.4,539,3,7,'url(#solder)');R(p,880+i*5.4,652,3,7,'url(#solder)');}
    connector(p,879,178,52,25,'flex');connector(p,883,448,76,30,'flex');connector(p,882,492,26,40,'flex');connector(p,987,489,21,33,'flex');
    // Unlabelled connector shells along the left edge.
    for(const [x,y,w,h]of [[37,418,62,51],[36,483,61,49],[36,552,61,63],[29,670,83,72]]){connector(s,x,y,w,h,'metal');}
    R(s,578,664,132,32,'#17212b','#738994',3);for(let i=0;i<12;i++)R(s,588+i*9,687,5,20,'url(#gold)');
    // RTC cell outside PCB and lead. No electrical assignment is implied.
    C(s,594,65,45,'#121c25','#45515a',2);C(s,591,64,32,'#252e35','#444e56',1);R(s,612,28,24,30,'#17222b','none',3);
    P(s,'M625 28 C675 -2 722 0 733 23 C741 56 720 64 723 105','#292c30',6);P(s,'M625 28 C675 -2 722 0 733 23 C741 56 720 64 723 105','#7e4234',2);connector(s,711,101,27,16,'flex');
    // Logical battery remains separate from artwork; do not depict uncertain contacts.
  }
  function moduleArt(s,d,p){
    traces(p,[['M110 348 H190 L232 391 V520',8],['M170 168 H596 V210 L628 244 V610',5],['M239 351 V369 L312 423 V624',9],['M440 352 V389 L498 447 V627',8],['M126 599 H247 L289 639 H612',6],['M208 352 L173 387 V603',5]]);
    [[112,112,535,96,130],[102,368,560,40,110],[111,520,90,120,60],[551,368,100,53,40],[117,609,493,40,120],[107,185,545,20,45],[645,180,35,408,55]].forEach(v=>passives(p,...v));
    for(const x of [117,258,399,540])ic(p,x,201,104,144,{pins:false});
    for(let i=0;i<5;i++){R(p,300+20*i,165,16,12,'url(#metal)','#c8d0c7',1);R(p,304+20*i,167,10,8,'#e0dfca');}
    for(const [x,y] of [[114,367],[651,175],[657,367],[117,597]]){R(p,x,y,9,9,'url(#gold)','#c6aa75',.8);C(p,x+4.5,y+4.5,1.5,'#d5bf92');}
    ic(p,202,384,215,203,{pins:false,die:true});
    ic(p,486,396,145,161,{pins:false,die:true});
    for(const [x,y,w,h] of [[108,121,29,40],[231,111,37,44],[373,109,33,38],[432,105,39,42],[482,117,32,32],[628,168,27,37],[631,296,25,40],[151,523,23,29],[151,559,24,33]])ic(p,x,y,w,h);
    R(p,95,665,580,30,'#0e354c','#75909c',1);
    for(let i=0;i<110;i++){if(i>=78&&i<=80)continue;
      R(p,98+i*5.15,666,3.25,29,'url(#gold)');
      P(p,'M'+(98+i*5.15+.5)+' 668 V692','#ffe1a0',.4);
    }
    // Editorial labels identify the owner's left/right reading, not original package markings.
    T(s,309,605,'US15W / POULSBO',{'text-anchor':'middle','font-size':14,fill:'#f4f3df','font-weight':'700'});
    T(s,558,580,'ATOM CPU',{'text-anchor':'middle','font-size':14,fill:'#f4f3df','font-weight':'700'});
    T(s,385,743,'PACKAGE IDENTIFICATION: OWNER-REPORTED',{'text-anchor':'middle','font-size':11,fill:'#bdced9'});
    for(const x of [170,311,452,593]){P(p,'M'+(x-13)+' 190 H'+(x+13),'#e1e7d9',1.1);}
    silk(p,108,191,125,164);silk(p,249,191,125,164);silk(p,390,191,125,164);silk(p,531,191,125,164);
  }
  function draw(mode){
    const d=views[mode],s=E('svg',{viewBox:'0 0 '+d.size.join(' '),role:'group','aria-label':d.title});
    defs(s,d);R(s,0,0,...d.size,'#101a23');R(s,0,0,...d.size,'url(#grid)');
    const p=base(s,d);seed=mode==='main'?21:34;
    if(mode==='main')mainArt(s,d,p);else moduleArt(s,d,p);
    for(const [x,y,r]of d.holes){C(s,x,y,r+2,'url(#gold)','#e6b374',1);C(s,x,y,r*.57,'#101a23','#8f6c46',1.3);P(s,'M'+(x-r*.72)+' '+(y-r*.28)+' A'+r*.8+' '+r*.8+' 0 0 1 '+(x+r*.26)+' '+(y-r*.72),'#f0d19a',.8);}
    if(mode==='main'){T(s,565,470,'MECHANICAL OPENING',{'text-anchor':'start','font-size':11,fill:'#8da7b3'});}
    // Transparent, keyboard-accessible hit regions with a numbered marker.
    for(const [i,a]of d.areas.entries()){
      const [id,title,x,y,w,h]=a,g=E('g',{role:'button',tabindex:0,'aria-label':title,'aria-pressed':'false','data-area':id,class:'layout-hotspot'});
      R(g,x-w/2,y-h/2,w,h,'transparent','#83d6dd',6).setAttribute('class','hitbox');
      const lx=x-w/2+15,ly=y-h/2+16;
      C(g,lx,ly,12,'#122e3e','#a7e3ee',1.5);T(g,lx,ly+4,String(i+1),{'text-anchor':'middle','font-size':12,fill:'#e6fbff','font-weight':'700'});
      s.append(g);
    }
    return s;
  }
  return {views,draw};
})();
