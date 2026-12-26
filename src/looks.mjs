// xy = inhibitor released by layer x acting on layer y. "Cinema" is the datasheet chain; others are creative variations.
const base={slope:.160,rg:.42,rb:.30,gr:.55,gb:.45,br:.18,bg:.42,printGamma:3.9,gammaR:1,gammaB:1,aim:.80,lightR:0,lightG:0,lightB:0,fade:0,mono:0,toneR:1,toneB:1,punch:.8};
export const looks=[
 {name:'Cinema',note:'Tungsten negative on print stock',...base},
 {name:'Crimson',note:'Saturated reds and blues',...base,rg:.80,rb:.50,gr:.58,gb:.26,br:.34,bg:.56,gammaR:1.03,printGamma:4.3,punch:1.3},
 {name:'Golden',note:'Warm skin, late sun',...base,printGamma:3.6,lightR:-.02,lightB:.035,aim:.8,gammaB:1.04},
 {name:'Night Drive',note:'Teal shadows, hot lights',...base,rg:.6,gr:.7,printGamma:4.1,gammaR:1.12,gammaB:.96,lightB:-.008},
 {name:'Portrait',note:'Soft and gentle',...base,slope:.142,printGamma:3.3,rg:.32,gr:.4,gb:.3,bg:.3,aim:.74,lightB:.01,punch:.5},
 {name:'Chrome',note:'Hard contrast slide film',...base,rg:.7,rb:.5,gr:.8,gb:.7,br:.4,bg:.65,printGamma:4.6,punch:1.2},
 {name:'Faded',note:'Old print, lifted blacks',...base,printGamma:3,rg:.3,gr:.35,aim:.76,fade:.7,lightR:-.015,lightB:.02,gammaB:.92},
 {name:'Silver',note:'Black and white',...base,mono:1,printGamma:4.2,toneR:1.01,toneB:.98}];
