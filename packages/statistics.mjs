import {heading, t} from './i18n.mjs';

// Input is a series of observations, separated by spaces, commas or newlines.
export default {
  summary: {
    label:'Sample', counter:'sample', document:true,
    parse({title,body,reference,form,locale},node) {
      const data = (form==='line'?title:body).trim();
      if (!data || /(^,|,\s*,|,$)/.test(data)) throw Error('Missing observation');
      const values = data.split(/[\s,]+/);
      if (values.length<2 || values.length>100000) throw Error('Expected 2 to 100000 observations');
      // Welford update for sample variance.
      let mean=0, m2=0;
      const sorted=values.map((s,i)=>{
        if(!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/.test(s))
          throw Error('Invalid observation '+(i+1)+': '+s);
        const x=Number(s), delta=x-mean;
        if(!x && /[1-9]/.test(s.split(/e/i)[0]))throw Error('Observation underflow');
        mean+=delta/(i+1);
        m2+=delta*(x-mean);
        return x;
      }).sort((a,b)=>a-b);
      const n=sorted.length, mid=n>>1;
      const median=n%2?sorted[mid]:sorted[mid-1]+(sorted[mid]-sorted[mid-1])/2;
      const fmt=x=>{
        if(!Number.isFinite(x))throw Error('Statistics out of range');
        return String(Number(x.toPrecision(6)));
      };
      if(m2===0 && sorted[0]!==sorted[n-1])throw Error('Variance underflow');
      return [
        node.heading(heading(locale,reference,form!=='line'?title:'')),
        node.text('n = '+n+'    '+t(locale,'Mean')+' = '+fmt(mean)+'    '+t(locale,'SampleSD')+' = '+fmt(Math.sqrt(m2/(n-1)))),
        node.text(t(locale,'Median')+' = '+fmt(median)+'    '+t(locale,'Range')+' = '+fmt(sorted[0])+t(locale,'to')+fmt(sorted[n-1]))
      ];
    }
  }
};
