import {heading} from './i18n.mjs';
import {convertUnits, formatMeasurement} from 'typiset:native';

export default {
  measure:{
    label:'Measurement', counter:'measurement', document:true,
    parse({title,body,reference,form,locale},node) {
      const out = [node.heading(heading(locale, reference, form!=='line' ? title : ''))];
      const lines = (form==='line' ? title : body).trim().split('\n');
      for (const [i,line] of lines.entries()) {
        if (!line.trim()) continue;
        try {
          out.push(node.equation(formatMeasurement(line.trim())));
        } catch (error) {
          throw Error('Reading '+(i+1)+': '+error.message);
        }
      }
      if (out.length===1) throw Error('Expected at least one measurement');
      return out;
    }
  },
  convert:{
    label:'Conversion', counter:'conversion',
    document:true,
    parse({title,body,reference,form,locale},node) {
      const out=[node.heading(heading(locale, reference, body ? title : ''))];
      for (const line of (form==='line'?title:body.trim()).split(/\n+/)) {
        const converted=convertUnits(line.trim());
        const fmt=x=>String(Number(x.toPrecision(12))).replace(/e\+?(-?\d+)/,'\\times10^{$1}');
        out.push(node.equation(fmt(converted.value)+'\\,'+converted.fromTex+'='+fmt(converted.result)+'\\,'+converted.toTex));
      }
      return out;
    }
  }
};
