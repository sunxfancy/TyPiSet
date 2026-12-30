// Language packages shipped with the compiler. Add new ones here and in cmake/Resources.cmake.
// citations.mjs, refs.mjs and bibliography.mjs own their document syntax and stay always on.
// Commands available without @import.
export const preloaded = ['academic', 'algorithms'];

// Commands available after @import.
export const builtins = [
  'align', 'charts', 'chemistry', 'circuit', 'figures', 'flow', 'gantt',
  'listings', 'plot', 'sequence', 'statistics', 'tables', 'units'
];
