@import sequence
@article
# Resolving a Cached Request
@author Systems Notes

## Synchronous lookup

In [#lookup] the resolver parses the key locally before querying the cache. The inner activation ends when parsing returns. The outer request stays active until the client receives its response.

@sequence #lookup A cache hit
  Client => Resolver: fetch
  Resolver => Resolver: parse
  return: key
  Resolver => Cache: lookup
  return: value
  return: response

## Background refresh

A refresh notification needs no synchronous return. The worker can schedule its own retry.

@sequence #refresh Retry notification
  Cache -> Worker: stale
  Worker -> Worker: retry
  Worker --> Cache: updated
