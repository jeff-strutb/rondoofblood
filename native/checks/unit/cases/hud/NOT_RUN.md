# What the HUD routines are that the unit harness cannot run (stage 6, the HUD)

A routine the harness cannot run is checked by reading against the record and by playing the native game. For each, what it
reaches outside (the harness traps these and reports them with the routine's name):

| Routine (record) | Native form | What it reaches outside |
|---|---|---|
| `AndVramData`, `OrVramData` (and the Long copies), `SetVramAddresses`, `SetVramAddressesLong`, `SetStageTileVramAddress`, `SetStageTileVramAddressLong` | `health_bar_set`, `tile_rows_blend` (the address is an argument; the word is read and written whole) | the video controller's ports (address and data) |
| `SetHealthBarAddress`, `SetHealthBarAddressLong` | `health_bar_word` | `SetVramAddresses`, so the video controller's ports |
| `BlendStageTileRows`, `BlendStageRowPair`, `BlendStageRowChanges` | `tile_rows_blend`, `row_pair_blend`, `row_changes_blend` | the video controller's data port (the words are read and written through it) and, for the tile rows, the stage's second bank the stage's start maps |
| `BlendStageStockRows`, `BlendStageScoreAddRows`, `BlendStageScoreRows`, `BlendStockRows`, `BlendStageRowsOfPlayer`, `BlendStageScoreRowsLong` | `stock_blend`, `score_add_blend`, `score_blend` | the same, and the bank mapping (`tam`) that the native game has no use for |
| `StepStageFrame`, `StepStageFrameLong`, `StepStageSequence` | `stage_tick`, `stage_sequence_step` | the blends above, the stage's script and list channels (code at the overlay's addresses) and the sound driver's command (`SoundCommand`, banks of its own) |
| `StageScriptByWave` | `stage_script_by_wave` | the stage's overlay (sector 024E, which the harness's residency table refuses: the sector's routines cross a page) |

What the harness can run, and does (cases/hud/hud.cases): `StageDemoPadStep` (with `StageDemoPadPlay`). Not converted:
`StageDemoPadRecord` and `StageDemoPadRecordNext`, which nothing reaches (the record's own header).
The blends' arithmetic is not checked by a case; it is checked by reading it against the record and by the stage's play:
the score, the stock and the hearts on the screen as the numbers change, and the health bar's points lit and put out.
