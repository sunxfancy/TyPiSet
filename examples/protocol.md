@article

# Measuring Query Latency Under Load
@author Systems Methods Group
@abstract We describe a procedure for comparing two query engines. Paired requests control for query complexity. Alternating the execution order reduces bias from cache warming.
@keywords benchmarking, latency, paired samples

## Protocol {#protocol}

The procedure and the archival requirements appear in [§protocol, §archive]. Repeat [#measure] whenever the input changes.

1. Prepare the workload. {#prepare}
   1) Sample queries with a fixed random seed.
   1) Save the query order and a snapshot of the data.
1. Run the experiment. {#run}
   1) Warm both engines with a separate workload.
   1) Measure elapsed time for each query pair. {#measure}
      Alternate which engine runs first.
   1) Keep failed requests in a separate log.
1. Report the median paired difference. {#report}

## Reproducibility {#archive}

To repeat [§protocol], archive inputs from [#prepare] alongside the [median paired difference](#report). Include the engine versions, clock resolution and number of failed requests.
