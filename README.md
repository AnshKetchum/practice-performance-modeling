# Practice Hardware Performance Models 

Practice Implementations of Performance C Models and Transaction Level Models (TLMs, TLM 2.0) for hardware applications

Currently contains working perf models for - 
1. Fifo (First In First Out) Queues, works with 32-bit transactions
2. Direct Mapped Cache Controller

Transaction Level Models (SystemC)
1. Memory / Micro CPU simulations


# Setup 

Setup up a nix shell with `nix develop`. That's it!

## Notes on terminology - 
1. **Loosely Timed Model** : Fast functional simulations
2. **Approximately Timed Model** : Cycle Accurate Simulations

`fifo`, for example has a AT C-model and a LT TLM model.