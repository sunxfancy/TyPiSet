import {heading} from './i18n.mjs';

const day = 86400000;
const months = ['Jan','Feb','Mar','Apr','May','Jun','Jul','Aug','Sep','Oct','Nov','Dec'];

function clipLabel(text, max = 128) {
  const value = String(text);
  if (value.length <= max) return value;
  return value.slice(0, max);
}

function emit(draw, op) {
  if (draw.length >= 512) throw Error('Drawing exceeds 512 items');
  if (op[0] === 'text') {
    op[4] = clipLabel(op[4]);
    if (!op[4]) return;
  }
  draw.push(op);
}

function isoDay(ms) {
  return new Date(ms).toISOString().slice(0, 10);
}

function parseLegacyDate(s) {
  const ms = Date.parse(s + 'T00:00:00Z');
  if (!Number.isFinite(ms) || isoDay(ms) !== s) throw Error('Invalid date ' + s);
  return ms / day;
}

function parseAnyDate(raw) {
  const s = raw.trim();
  let m = /^(\d{4})-(\d\d)-(\d\d)(?:[T ](\d\d)(?::(\d\d))?)?$/.exec(s);
  if (m) {
    const iso = m[1] + '-' + m[2] + '-' + m[3];
    const ms = Date.parse(iso + 'T00:00:00Z');
    if (!Number.isFinite(ms) || isoDay(ms) !== iso) throw Error('Invalid date ' + s);
    const hour = m[4] === undefined ? 0 : Number(m[4]);
    const minute = m[5] === undefined ? 0 : Number(m[5]);
    if (hour > 23 || minute > 59) throw Error('Invalid time ' + s);
    return ms + hour * 3600000 + minute * 60000;
  }
  m = /^(\d{4})\/(\d\d)\/(\d\d)$/.exec(s);
  if (m) return parseAnyDate(m[1] + '-' + m[2] + '-' + m[3]);
  m = /^(\d\d)\.(\d\d)\.(\d{4})$/.exec(s);
  if (m) return parseAnyDate(m[3] + '-' + m[2] + '-' + m[1]);
  m = /^(\d{1,2})\/(\d{1,2})\/(\d{4})$/.exec(s);
  if (m) {
    const dayNum = Number(m[1]), month = Number(m[2]);
    if (month < 1 || month > 12 || dayNum < 1 || dayNum > 31) throw Error('Invalid date ' + s);
    return parseAnyDate(m[3] + '-' + String(month).padStart(2, '0') + '-' + String(dayNum).padStart(2, '0'));
  }
  throw Error('Invalid date ' + s);
}

const legacyTask = /^([^:]+):\s*(\d{1,4}d|milestone)(?:\s+progress\s+(\d{1,3}))?(?:\s+(?:after\s+(.+)|at\s+(\d{4}-\d\d-\d\d)))?$/;
const legacyGroup = /^group\s+(.{1,40})$/;
const legacyStart = /^start\s+(\d{4}-\d\d-\d\d)$/;

function isLegacy(body) {
  const lines = body.trim().split(/\n+/).map(line => line.trim()).filter(Boolean);
  if (!lines.length) return true;
  return lines.every((line, i) =>
    legacyStart.test(line) || legacyGroup.test(line) || legacyTask.test(line) && i >= 0);
}

function parseLegacy({title, body, reference, locale}, n) {
  const tasks = [], names = new Map();
  let origin = null, end = 0, group = '';
  const groups = [];
  for (const line of body.trim().split(/\n+/)) {
    const epoch = legacyStart.exec(line.trim());
    if (epoch) {
      if (tasks.length || origin !== null || groups.length) throw Error('Put one start date before all tasks');
      origin = parseLegacyDate(epoch[1]);
      continue;
    }
    const band = legacyGroup.exec(line.trim());
    if (band) {
      group = band[1].trim();
      if (!group) throw Error('Expected a group name');
      groups.push({name: group, from: tasks.length, to: tasks.length});
      continue;
    }
    const m = legacyTask.exec(line.trim());
    if (!m) throw Error('Expected Task: 3d or milestone, optionally followed by progress, after or at');
    const milestone = m[2] === 'milestone';
    const duration = milestone ? 0 : Number(m[2].slice(0, -1));
    if (!milestone && !duration) throw Error('Expected a positive duration');
    const progress = m[3] === undefined ? null : Number(m[3]);
    if (progress !== null && (milestone || progress > 100)) throw Error('Progress is 0-100 on a task bar');
    const dependencies = [];
    const name = m[1].trim();
    if (names.has(name)) throw Error('Duplicate task ' + name);
    let start = tasks.at(-1)?.end || 0;
    if (m[4]) {
      const deps = m[4].split(/\s*,\s*/);
      if (new Set(deps).size !== deps.length) throw Error('Duplicate dependency');
      start = Math.max(...deps.map(id => {
        if (!names.has(id)) throw Error('Expected preceding task ' + id);
        dependencies.push(names.get(id));
        return names.get(id).end;
      }));
    }
    if (m[5]) {
      if (origin === null) throw Error('Specify start YYYY-MM-DD first');
      start = parseLegacyDate(m[5]) - origin;
      if (start < 0) throw Error('Task precedes project start');
    }
    const task = {name, start, end: start + duration, milestone, dependencies, progress, group, row: tasks.length};
    tasks.push(task);
    names.set(name, task);
    end = Math.max(end, task.end);
    if (groups.length) groups.at(-1).to = tasks.length;
  }
  if (groups.some(item => item.to === item.from)) throw Error('A group needs at least one task');
  if (!tasks.length || tasks.length > 14 || end > 3660) throw Error('Use 1-14 tasks and at most 3660 days');
  const iso = t => new Date((origin + t) * day).toISOString();
  if (origin !== null && iso(end).startsWith('+')) throw Error('Schedule exceeds year 9999');
  const offset = origin !== null && iso(0).slice(0, 4) !== iso(end).slice(0, 4) ? 16 : 0;
  const d = [], bottom = 29 + offset + tasks.length * 27;
  const x = t => Math.round(110 + 268 * t / Math.max(1, end)), y = row => 37 + offset + row * 27;
  const ticks = Math.min(6, end);
  for (let i = 0; i <= ticks; i++) {
    const t = ticks ? Math.round(i * end / ticks) : 0;
    const label = origin === null ? 'D' + (t + 1) : iso(t).slice(5, 10);
    if (offset) d.push(['text', x(t), 10, 42, iso(t).slice(0, 4)]);
    d.push(['grid', x(t), 21 + offset, x(t), bottom], ['text', x(t), 10 + offset, 42, label]);
  }
  for (const {dependencies, start, row} of tasks) {
    if (!dependencies.length) continue;
    const join = y(row) - 14, target = x(start);
    let left = target;
    for (const dep of dependencies) {
      const source = x(dep.end);
      left = Math.min(left, source);
      d.push(['line', source, y(dep.row) + 7, source, join]);
    }
    if (left < target) d.push(['line', left, join, target, join]);
    d.push(['arrow', target, join, target, y(row) - 7]);
  }
  for (const band of groups) {
    const members = tasks.slice(band.from, band.to);
    const left = x(Math.min(...members.map(task => task.start)));
    const right = x(Math.max(...members.map(task => task.end)));
    const top = y(members[0].row) - 12, base = y(members.at(-1).row) + 12;
    d.push(['box', left, top, Math.max(left + 1, right), base],
           ['text', Math.round((left + right) / 2), top + 8, 80, band.name]);
  }
  for (const {name, start, end, row, milestone, progress} of tasks) {
    const cy = y(row), cx = x(start), stop = Math.max(cx + 1, x(end));
    d.push(['text', 51, cy, 96, name]);
    if (milestone) d.push(['diamond', cx - 7, cy - 7, cx + 7, cy + 7]);
    else if (progress === null) d.push(['fill', cx, cy - 7, stop, cy + 7]);
    else {
      const done = cx + Math.round((stop - cx) * progress / 100);
      d.push(['box', cx, cy - 7, stop, cy + 7]);
      if (progress) d.push(['fill', cx, cy - 7, Math.max(cx + 1, done), cy + 7]);
    }
  }
  return [n.heading(heading(locale, reference, title)), n.drawing(400, bottom + 2, d)];
}

function unitMs(unit) {
  if (unit === 'hour') return 3600000;
  if (unit === 'week') return 7 * day;
  if (unit === 'month') return 30 * day;
  return day;
}

function parseDuration(token, unit) {
  if (token === 'milestone') return {milestone: true, span: 0};
  const m = /^(\d{1,4})(h|d|w|m)$/.exec(token);
  if (!m) throw Error('Expected duration 3d, 4h, 2w, 1m or milestone');
  const n = Number(m[1]);
  if (!n) throw Error('Expected a positive duration');
  const scale = {h: 3600000, d: day, w: 7 * day, m: 30 * day}[m[2]];
  return {milestone: false, span: n * scale / unitMs(unit)};
}

function addMonths(ms, count) {
  const date = new Date(ms);
  const day = date.getUTCDate();
  date.setUTCDate(1);
  date.setUTCMonth(date.getUTCMonth() + count);
  const last = new Date(Date.UTC(date.getUTCFullYear(), date.getUTCMonth() + 1, 0)).getUTCDate();
  date.setUTCDate(Math.min(day, last));
  return date.getTime();
}

function slotOf(ms, origin, unit) {
  if (unit !== 'month') return (ms - origin) / unitMs(unit);
  const start = new Date(origin), at = new Date(ms);
  let months = (at.getUTCFullYear() - start.getUTCFullYear()) * 12 + (at.getUTCMonth() - start.getUTCMonth());
  const anchor = addMonths(origin, months);
  if (ms < anchor) {
    months -= 1;
  }
  const from = addMonths(origin, months);
  const to = addMonths(origin, months + 1);
  return months + (ms - from) / Math.max(1, to - from);
}

function timeAt(origin, slot, unit) {
  if (unit !== 'month') return origin + slot * unitMs(unit);
  const whole = Math.floor(slot + 1e-9);
  const frac = slot - whole;
  const from = addMonths(origin, whole);
  const to = addMonths(origin, whole + 1);
  return from + frac * (to - from);
}

function formatTitle(ms, row) {
  const iso = new Date(ms).toISOString();
  if (row === 'year') return iso.slice(0, 4);
  if (row === 'month') return months[new Date(ms).getUTCMonth()];
  if (row === 'week') return 'W' + String(Math.ceil(new Date(ms).getUTCDate() / 7));
  if (row === 'hour') return iso.slice(11, 16);
  return iso.slice(5, 10);
}

function parseExtended({title, body, reference, locale}, n) {
  const tasks = [], names = new Map(), extras = [];
  const groups = [], stack = [];
  let origin = null, unit = 'day', end = 0;
  let titles = null, vrules = null, barStyle = 'fill', labelMode = 'left', hgrid = false;
  let today = null, startWritten = '';
  const lines = body.trim().split(/\n+/);
  for (const raw of lines) {
    const line = raw.trim();
    if (!line) continue;
    let m;
    if ((m = /^start\s+(.+)$/.exec(line))) {
      if (tasks.length || origin !== null || groups.length) throw Error('Put one start date before all tasks');
      origin = parseAnyDate(m[1]);
      startWritten = m[1].trim();
      continue;
    }
    if ((m = /^unit\s+(hour|day|week|month)$/.exec(line))) {
      if (tasks.length) throw Error('Set the time unit before tasks');
      unit = m[1];
      continue;
    }
    if ((m = /^titles\s+(.+)$/.exec(line))) {
      titles = m[1].split(/[,\s]+/).map(s => s.trim()).filter(Boolean);
      if (!titles.length || titles.some(item => !['year', 'month', 'week', 'day', 'hour'].includes(item)))
        throw Error('Expected title rows year, month, week, day or hour');
      continue;
    }
    if ((m = /^vrules\s+(on|off|day|week|month)$/.exec(line))) {
      vrules = m[1];
      continue;
    }
    if ((m = /^style\s+(fill|box|outline)$/.exec(line))) {
      barStyle = m[1] === 'outline' ? 'box' : m[1];
      continue;
    }
    if ((m = /^bar\s+(fill|box|outline)$/.exec(line))) {
      barStyle = m[1] === 'outline' ? 'box' : m[1];
      continue;
    }
    if ((m = /^labels\s+(left|bar|inside|progress|inline)$/.exec(line))) {
      labelMode = m[1] === 'inside' ? 'bar' : m[1];
      continue;
    }
    if ((m = /^hgrid\s+(on|off)$/.exec(line))) {
      hgrid = m[1] === 'on';
      continue;
    }
    if ((m = /^today\s+(.+)$/.exec(line))) {
      if (origin === null) throw Error('Specify start before today');
      today = slotOf(parseAnyDate(m[1]), origin, unit);
      continue;
    }
    if ((m = /^vline\s+(.+)$/.exec(line))) {
      extras.push({kind: 'vline', at: m[1]});
      continue;
    }
    if ((m = /^note\s+(\S+)\s+(.{1,80})$/.exec(line))) {
      extras.push({kind: 'note', at: m[1], text: m[2]});
      continue;
    }
    if ((m = /^rule\s+(.+)$/.exec(line))) {
      extras.push({kind: 'vline', at: m[1]});
      continue;
    }
    if (line === 'end' || line === 'endgroup') {
      if (!stack.length) throw Error('Unexpected group end');
      const band = stack.pop();
      if (band.to === band.from) throw Error('A group needs at least one task');
      continue;
    }
    if ((m = /^group\s+(.{1,40})$/.exec(line))) {
      const name = m[1].trim();
      if (!name) throw Error('Expected a group name');
      const band = {name, from: tasks.length, to: tasks.length, depth: stack.length, parent: stack.at(-1) || null};
      groups.push(band);
      stack.push(band);
      continue;
    }
    m = /^([^:]+):\s*(milestone|\d{1,4}[hdwm])(?:\s+progress\s+(\d{1,3}))?(?:\s+label\s+(.{1,40}))?(?:\s+(?:(ss|ff|sf|fs)\s+)?after\s+(.+)|(?:\s+at\s+(.+)))?$/.exec(line);
    if (!m) throw Error('Expected Task: 3d or milestone, optionally followed by progress, label, after or at');
    const name = m[1].trim();
    if (names.has(name)) throw Error('Duplicate task ' + name);
    const duration = parseDuration(m[2], unit);
    const progress = m[3] === undefined ? null : Number(m[3]);
    if (progress !== null && (duration.milestone || progress > 100)) throw Error('Progress is 0-100 on a task bar');
    const caption = m[4] ? m[4].trim() : '';
    const link = (m[5] || 'fs').toLowerCase();
    const dependencies = [];
    let start = tasks.at(-1)?.end || 0;
    if (m[6]) {
      const deps = m[6].split(/\s*,\s*/);
      if (new Set(deps).size !== deps.length) throw Error('Duplicate dependency');
      const points = deps.map(id => {
        if (!names.has(id)) throw Error('Expected preceding task ' + id);
        const dep = names.get(id);
        dependencies.push(dep);
        if (link === 'ss' || link === 'sf') return dep.start;
        return dep.end;
      });
      if (link === 'fs' || link === 'ss') start = Math.max(...points);
      else start = Math.max(...points) - duration.span;
      if (start < 0) start = 0;
    }
    if (m[7]) {
      if (origin === null && !/^\d+(?:\.\d+)?$/.test(m[7])) throw Error('Specify start before calendar dates');
      if (/^\d+(?:\.\d+)?$/.test(m[7])) start = Number(m[7]);
      else {
        if (origin === null) throw Error('Specify start before calendar dates');
        start = slotOf(parseAnyDate(m[7]), origin, unit);
      }
      if (start < 0) throw Error('Task precedes project start');
    }
    const task = {
      name, start, end: start + duration.span, milestone: duration.milestone,
      dependencies, progress, caption, link, group: stack.at(-1)?.name || '',
      row: tasks.length
    };
    tasks.push(task);
    names.set(name, task);
    end = Math.max(end, task.end);
    for (const band of stack) band.to = tasks.length;
  }
  if (stack.length) throw Error('Unclosed group');
  if (groups.some(item => item.to === item.from)) throw Error('A group needs at least one task');
  if (!tasks.length || tasks.length > 24) throw Error('Use 1-24 tasks');
  const spanLimit = unit === 'hour' ? 24 * 60 : unit === 'week' ? 520 : unit === 'month' ? 240 : 3660 * 4;
  if (end > spanLimit) throw Error('Schedule exceeds the time-slot limit');
  if (origin !== null) {
    const last = origin + end * unitMs(unit);
    if (new Date(last).toISOString().startsWith('+')) throw Error('Schedule exceeds year 9999');
  }
  const titleRows = titles || (origin === null ? ['day'] :
    unit === 'hour' ? ['day', 'hour'] : unit === 'month' ? ['year', 'month'] :
    unit === 'week' ? ['month', 'week'] : ['month', 'day']);
  const noteBand = extras.some(item => item.kind === 'note') ? 22 : 0;
  const showStart = Boolean(startWritten) && unit !== 'month';
  const header = 18 + titleRows.length * 16 + noteBand + (showStart ? 16 : 0);
  const rowH = 24;
  const rows = [];
  const opened = new Set();
  for (const task of tasks) {
    for (const band of groups) {
      if (band.from === task.row && !opened.has(band)) {
        rows.push({kind: 'group', band});
        opened.add(band);
      }
    }
    rows.push({kind: 'task', task});
  }
  const d = [];
  const leftPad = 128;
  const bottom = header + 10 + rows.length * rowH;
  const x = t => Math.round(leftPad + 250 * t / Math.max(1e-6, end));
  const yLine = row => header + 18 + row * rowH;
  const y = row => yLine(rows.findIndex(line => line.kind === 'task' && line.task.row === row));
  const slotCount = Math.max(1, Math.ceil(end - 1e-9));
  const columns = (unit === 'hour' && slotCount <= 24) || (unit === 'month' && slotCount <= 12)
    ? slotCount : Math.min(8, slotCount);
  const showRules = vrules === null || vrules === 'on' || vrules === 'day';
  const titleAt = (t, row) => {
    if (origin === null) return row === 'hour' ? String(Math.round(t)) : 'D' + (Math.round(t) + 1);
    return formatTitle(timeAt(origin, t, unit), row);
  };
  titleRows.forEach((row, idx) => {
    if (row === 'hour') {
      for (let i = 0; i < columns; i++) {
        const t = (i + 0.5) * end / columns;
        emit(d, ['text', x(t), 12 + idx * 16 + (showStart ? 16 : 0), 36, titleAt(i * end / columns, 'hour')]);
      }
      return;
    }
    let start = 0, prev = titleAt(0, row);
    for (let i = 1; i <= columns; i++) {
      const edge = i === columns ? end : i * end / columns;
      const label = i === columns ? prev : titleAt(edge, row);
      if (label !== prev || i === columns) {
        const span = edge - start;
        const slot = end / columns;
        const wide = span > slot * 1.2;
        const cx = wide ? x(start) + 22 : Math.round((x(start) + x(edge)) / 2);
        emit(d, ['text', cx, 12 + idx * 16 + (showStart ? 16 : 0), Math.max(28, Math.min(80, x(edge) - x(start) - 2)), prev]);
        start = edge;
        prev = label;
      }
    }
  });
  if (showStart) emit(d, ['text', 56, 12, 96, startWritten]);
  for (let i = 0; i <= columns; i++) {
    const t = i === columns ? end : i * end / columns;
    if (showRules) emit(d, ['grid', x(t), header, x(t), bottom]);
  }
  const resolveAt = token => {
    if (/^\d+(?:\.\d+)?$/.test(token)) return Number(token);
    if (origin === null) throw Error('Specify start before calendar marks');
    return slotOf(parseAnyDate(token), origin, unit);
  };
  if (hgrid) {
    for (let r = 0; r <= rows.length; r++) {
      const yy = header + 8 + r * rowH;
      emit(d, ['line', leftPad, yy, 378, yy]);
    }
  }
  if (vrules && vrules !== 'on' && vrules !== 'off' && origin !== null) {
    const step = unit === 'month'
      ? (vrules === 'month' ? 1 : vrules === 'week' ? 0.25 : 1 / 30)
      : vrules === 'week' ? 7 * day / unitMs(unit) : vrules === 'month' ? 30 * day / unitMs(unit) : day / unitMs(unit);
    for (let t = 0; t <= end + 1e-9 && d.length < 500; t += step)
      emit(d, ['line', x(t), header, x(t), bottom]);
  }
  if (today !== null && today >= 0 && today <= end) {
    emit(d, ['line', x(today), header, x(today), bottom]);
    emit(d, ['text', Math.min(372, x(today) + 22), Math.max(12, header - 10), 36, 'today']);
  }
  for (const extra of extras) {
    const t = resolveAt(extra.at);
    if (t < 0 || t > end) throw Error('Mark outside the schedule');
    if (extra.kind === 'vline') {
      emit(d, ['line', x(t), header, x(t), bottom]);
      emit(d, ['text', Math.min(372, x(t) + 18), bottom - 8, 32, 'rule']);
    } else emit(d, ['text', x(t), header - 16, 70, extra.text]);
  }
  for (const band of groups) {
    const members = tasks.slice(band.from, band.to);
    const left = x(Math.min(...members.map(task => task.start)));
    const right = x(Math.max(...members.map(task => task.end)));
    const top = y(members[0].row) - 10 - band.depth * 2;
    const base = y(members.at(-1).row) + 10 + band.depth * 2;
    emit(d, ['box', Math.max(leftPad - 8, left - band.depth * 2), Math.max(header, top),
             Math.max(left + 1, right + band.depth * 2), Math.min(bottom, base)]);
  }
  for (const task of tasks) {
    if (!task.dependencies.length) continue;
    const join = y(task.row) - 12;
    const targetT = (task.link === 'ff' || task.link === 'sf') ? task.end : task.start;
    const target = x(targetT);
    let left = target, right = target;
    for (const dep of task.dependencies) {
      const sourceT = (task.link === 'ss' || task.link === 'sf') ? dep.start : dep.end;
      const source = x(sourceT);
      left = Math.min(left, source);
      right = Math.max(right, source);
      emit(d, ['line', source, y(dep.row) + 6, source, join]);
    }
    if (left < right) emit(d, ['line', left, join, right, join]);
    const tip = Math.min(bottom, y(task.row) - 6);
    if (tip > join) emit(d, ['arrow', target, join, target, tip]);
    else emit(d, ['line', target, join, target, y(task.row) - 6]);
    if (task.link && task.link !== 'fs') {
      const clear = task.milestone ? target + 8 : Math.max(target, x(task.end));
      emit(d, ['text', Math.min(384, clear + 18), y(task.row), 22, task.link]);
    }
  }
  rows.forEach((line, idx) => {
    if (line.kind === 'group')
      emit(d, ['text', 28 + line.band.depth * 14, yLine(idx), 70, line.band.name]);
  });
  for (const task of tasks) {
    const cy = y(task.row), cx = x(task.start), stop = Math.max(cx + 1, x(task.end));
    const shown = task.caption || task.name;
    if (labelMode !== 'inline') emit(d, ['text', 78, cy, 88, shown]);
    else emit(d, ['text', Math.min(360, cx + 28), cy - 12, 56, shown]);
    if (task.milestone) emit(d, ['diamond', cx - 6, cy - 6, cx + 6, cy + 6]);
    else if (task.progress === null) {
      emit(d, [barStyle === 'fill' ? 'fill' : 'box', cx, cy - 6, stop, cy + 6]);
    } else {
      const done = cx + Math.round((stop - cx) * task.progress / 100);
      emit(d, ['box', cx, cy - 6, stop, cy + 6]);
      if (task.progress) emit(d, ['fill', cx, cy - 6, Math.max(cx + 1, done), cy + 6]);
      if (labelMode === 'progress')
        emit(d, ['text', Math.min(390, stop + 16), cy, 36, String(task.progress) + '%']);
    }
    if (labelMode === 'bar' && !task.milestone)
      emit(d, ['text', Math.round((cx + stop) / 2), cy - 10, Math.max(24, stop - cx), shown]);
    if (labelMode === 'inside' && !task.milestone)
      emit(d, ['text', Math.round((cx + stop) / 2), cy, Math.max(24, stop - cx), shown]);
  }
  if (!d.length) throw Error('Empty schedule drawing');
  const height = Math.min(2000, bottom + 4);
  return [n.heading(heading(locale, reference, title)), n.drawing(400, height, d)];
}

export default {
  gantt: {
    label: 'Schedule', counter: 'schedule', document: true,
    parse(input, n) {
      return isLegacy(input.body) ? parseLegacy(input, n) : parseExtended(input, n);
    }
  }
};
