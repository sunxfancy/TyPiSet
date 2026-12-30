import {heading, t} from './i18n.mjs';
import {summarize} from 'typiset:native';

// Input is a series of observations, separated by spaces, commas or newlines.
export default {
  summary: {
    label:'Sample', counter:'sample', document:true,
    parse({title,body,reference,form,locale},node) {
      const data = (form==='line'?title:body).trim();
      const sample = summarize(data);
      const fmt=x=>{
        if(!Number.isFinite(x))throw Error('Statistics out of range');
        return String(Number(x.toPrecision(6)));
      };
      return [
        node.heading(heading(locale,reference,form!=='line'?title:'')),
        node.text('n = '+sample.n+'    '+t(locale,'Mean')+' = '+fmt(sample.mean)+'    '+t(locale,'SampleSD')+' = '+fmt(sample.deviation)),
        node.text(t(locale,'Median')+' = '+fmt(sample.median)+'    '+t(locale,'Range')+' = '+fmt(sample.low)+t(locale,'to')+fmt(sample.high))
      ];
    }
  }
};
