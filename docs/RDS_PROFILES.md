# RDS profiles

Basic, advanced and full profiles, meant to run over one engine (in NEXUSWAVE-AUDIO-DSP). Today the node has its own coder and scheduler (`core/rds_group.hpp`, `core/rds_encoder.hpp`, `core/rds_scheduler.hpp`), used only by its host tests: basic sends 0A, advanced adds 2A, full adds 4A, 14A and 14B. The settings and the groups are described in `docs/RDS.md`. Standards are to be reviewed before claiming any conformity.
