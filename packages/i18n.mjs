// Document strings for built-in and custom packages. Lookup falls back to English.
import {
  academicHeading as nativeAcademicHeading,
  authorList as nativeAuthorList,
  heading as nativeHeading,
  joinList as nativeJoinList,
  label as nativeLabel,
  pluralize as nativePluralize,
  resolveLocale as nativeResolveLocale,
  stepReference as nativeStepReference,
  translate
} from 'typiset:native';

export function resolveLocale(locale) {
  return nativeResolveLocale(locale ?? '');
}

export function t(locale, key) {
  return translate(locale ?? '', key);
}

export function label(locale, name) {
  return nativeLabel(locale ?? '', name);
}

export function heading(locale, reference, title) {
  return nativeHeading(locale ?? '', reference, title || '');
}

export function academicHeading(locale, reference, title, proof = false) {
  return nativeAcademicHeading(locale ?? '', reference, title || '', !!proof);
}

export function stepReference(locale, reference, step) {
  return nativeStepReference(locale ?? '', reference, step);
}

export function joinList(locale, items) {
  return nativeJoinList(locale ?? '', items);
}

export function pluralize(locale, name) {
  return nativePluralize(locale ?? '', name);
}

export function authorList(locale, names) {
  return nativeAuthorList(locale ?? '', names);
}
