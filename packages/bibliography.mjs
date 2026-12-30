// Plain-text BibTeX reader. Braces protect case and corporate author names.
// No expansion of TeX commands or external files.
import {formatBib as formatNative, readBib as readNative, readRef as readNativeRef} from 'typiset:native';

export function readRef(args) {
  return readNativeRef(String(args));
}

export function readBib(source) {
  if (typeof source !== 'string') throw Error('Expected BibTeX text');
  return readNative(source);
}

export function formatBib(r, chinese = false, mode = 0, style = 0) {
  return formatNative(r, !!chinese, mode, style);
}
