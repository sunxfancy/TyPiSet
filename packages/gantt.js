typiset.module('gantt',()=>({
  gantt:{
    label:'Schedule',counter:'schedule',document:true,
    parse({title,body,reference},n){
      const tasks=[], names=new Map(), day=86400000;
      const date=s=>{
        const ms=Date.parse(s+'T00:00:00Z');
        if(!Number.isFinite(ms)||new Date(ms).toISOString().slice(0,10)!==s)
          throw Error('Invalid date '+s);
        return ms/day;
      };
      let origin=null, end=0;
      for(const line of body.trim().split(/\n+/)){
        const epoch=/^start\s+(\d{4}-\d\d-\d\d)$/.exec(line.trim());
        if(epoch){
          if(tasks.length||origin!==null)throw Error('Put one start date before all tasks');
          origin=date(epoch[1]);continue;
        }
        const m=/^([^:]+):\s*(\d{1,4})d(?:\s+(?:after\s+(.+)|at\s+(\d{4}-\d\d-\d\d)))?$/.exec(line.trim());
        if(!m||!Number(m[2]))throw Error('Expected Task: 3d [after Task | at YYYY-MM-DD]');
        const name=m[1].trim();
        if(names.has(name))throw Error('Duplicate task '+name);
        let start=tasks.at(-1)?.end||0;
        if(m[3]){
          const deps=m[3].split(/\s*,\s*/);
          start=Math.max(...deps.map(id=>{
            if(!names.has(id))throw Error('Expected preceding task '+id);
            return names.get(id).end;
          }));
        }
        if(m[4]){
          if(origin===null)throw Error('Specify start YYYY-MM-DD first');
          start=date(m[4])-origin;
          if(start<0)throw Error('Task precedes project start');
        }
        const task={name,start,end:start+Number(m[2])};
        tasks.push(task);names.set(name,task);end=Math.max(end,task.end);
      }
      if(!tasks.length||tasks.length>14||end>3660)throw Error('Use 1-14 tasks and at most 3660 days');
      const d=[], bottom=29+tasks.length*27, x=t=>Math.round(110+268*t/end);
      const ticks=Math.min(6,end);
      for(let i=0;i<=ticks;i++){
        const t=Math.round(i*end/ticks);
        const label=origin===null?'D'+(t+1):new Date((origin+t)*day).toISOString().slice(5,10);
        d.push(['grid',x(t),21,x(t),bottom],['text',x(t),10,42,label]);
      }
      tasks.forEach(({name,start,end},i)=>{
        const y=37+i*27;
        d.push(['text',51,y,96,name],['fill',x(start),y-7,Math.max(x(start)+1,x(end)),y+7]);
      });
      return [n.heading(reference+(title?'. '+title:'')),n.drawing(400,bottom+2,d)];
    }
  }
}));
