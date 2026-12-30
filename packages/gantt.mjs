import {heading} from './i18n.mjs';

export default {
  gantt:{
    label:'Schedule',counter:'schedule',document:true,
    parse({title,body,reference,locale},n){
      const tasks=[], names=new Map(), day=86400000;
      const date=s=>{
        const ms=Date.parse(s+'T00:00:00Z');
        if(!Number.isFinite(ms)||new Date(ms).toISOString().slice(0,10)!==s)
          throw Error('Invalid date '+s);
        return ms/day;
      };
      let origin=null, end=0, group='';
      const groups=[];
      for(const line of body.trim().split(/\n+/)){
        const epoch=/^start\s+(\d{4}-\d\d-\d\d)$/.exec(line.trim());
        if(epoch){
          if(tasks.length||origin!==null||groups.length)throw Error('Put one start date before all tasks');
          origin=date(epoch[1]);continue;
        }
        const band=/^group\s+(.{1,40})$/.exec(line.trim());
        if(band){
          group=band[1].trim();
          if(!group)throw Error('Expected a group name');
          groups.push({name:group,from:tasks.length,to:tasks.length});
          continue;
        }
        const m=/^([^:]+):\s*(\d{1,4}d|milestone)(?:\s+progress\s+(\d{1,3}))?(?:\s+(?:after\s+(.+)|at\s+(\d{4}-\d\d-\d\d)))?$/.exec(line.trim());
        if(!m)throw Error('Expected Task: 3d or milestone, optionally followed by progress, after or at');
        const milestone=m[2]==='milestone';
        const duration=milestone?0:Number(m[2].slice(0,-1));
        if(!milestone && !duration)throw Error('Expected a positive duration');
        const progress=m[3]===undefined?null:Number(m[3]);
        if(progress!==null && (milestone || progress>100))throw Error('Progress is 0-100 on a task bar');
        const dependencies=[];
        const name=m[1].trim();
        if(names.has(name))throw Error('Duplicate task '+name);
        let start=tasks.at(-1)?.end||0;
        if(m[4]){
          const deps=m[4].split(/\s*,\s*/);
          if(new Set(deps).size!==deps.length)throw Error('Duplicate dependency');
          start=Math.max(...deps.map(id=>{
            if(!names.has(id))throw Error('Expected preceding task '+id);
            dependencies.push(names.get(id));
            return names.get(id).end;
          }));
        }
        if(m[5]){
          if(origin===null)throw Error('Specify start YYYY-MM-DD first');
          start=date(m[5])-origin;
          if(start<0)throw Error('Task precedes project start');
        }
        const task={name,start,end:start+duration,milestone,dependencies,progress,group,row:tasks.length};
        tasks.push(task);names.set(name,task);end=Math.max(end,task.end);
        if(groups.length)groups.at(-1).to=tasks.length;
      }
      if(groups.some(item=>item.to===item.from))throw Error('A group needs at least one task');
      if(!tasks.length||tasks.length>14||end>3660)throw Error('Use 1-14 tasks and at most 3660 days');
      const iso=t=>new Date((origin+t)*day).toISOString();
      if(origin!==null && iso(end).startsWith('+'))throw Error('Schedule exceeds year 9999');
      const offset=origin!==null && iso(0).slice(0,4)!==iso(end).slice(0,4)?16:0;
      const d=[], bottom=29+offset+tasks.length*27;
      const x=t=>Math.round(110+268*t/Math.max(1,end)), y=row=>37+offset+row*27;
      const ticks=Math.min(6,end);
      for(let i=0;i<=ticks;i++){
        const t=ticks?Math.round(i*end/ticks):0;
        const label=origin===null?'D'+(t+1):iso(t).slice(5,10);
        if(offset)d.push(['text',x(t),10,42,iso(t).slice(0,4)]);
        d.push(['grid',x(t),21+offset,x(t),bottom],['text',x(t),10+offset,42,label]);
      }
      // Merge explicit dependencies in the gap above the successor. Draw
      // connectors first so that unrelated task bars remain legible.
      for(const {dependencies,start,row} of tasks){
        if(!dependencies.length)continue;
        const join=y(row)-14, target=x(start);
        let left=target;
        for(const dep of dependencies){
          const source=x(dep.end);
          left=Math.min(left,source);
          d.push(['line',source,y(dep.row)+7,source,join]);
        }
        if(left<target)d.push(['line',left,join,target,join]);
        d.push(['arrow',target,join,target,y(row)-7]);
      }
      for(const band of groups){
        const members=tasks.slice(band.from,band.to);
        const left=x(Math.min(...members.map(task=>task.start)));
        const right=x(Math.max(...members.map(task=>task.end)));
        const top=y(members[0].row)-12, base=y(members.at(-1).row)+12;
        d.push(['box',left,top,Math.max(left+1,right),base],
               ['text',Math.round((left+right)/2),top+8,80,band.name]);
      }
      for(const {name,start,end,row,milestone,progress} of tasks){
        const cy=y(row), cx=x(start), stop=Math.max(cx+1,x(end));
        d.push(['text',51,cy,96,name]);
        if(milestone)d.push(['diamond',cx-7,cy-7,cx+7,cy+7]);
        else if(progress===null)d.push(['fill',cx,cy-7,stop,cy+7]);
        else{
          const done=cx+Math.round((stop-cx)*progress/100);
          d.push(['box',cx,cy-7,stop,cy+7]);
          if(progress)d.push(['fill',cx,cy-7,Math.max(cx+1,done),cy+7]);
        }
      }
      return [n.heading(heading(locale,reference,title)),n.drawing(400,bottom+2,d)];
    }
  }
};
