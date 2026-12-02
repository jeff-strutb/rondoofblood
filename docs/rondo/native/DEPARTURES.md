# Departures from the record: proposed, not applied

Each entry is a place where the record (the certified original behaviour) does something a native port may want to do
differently. Nothing here is applied until Jeff rules; the native code keeps the record's behaviour.

## 1. Maria's held landing freezes the game (MariaHurtHeldLanding 01DF:5F7, MariaHurtHeldLandingFeet 01DF:601)

- Record: when Maria is hit with the hold (bit 5) and the knock lands her on a marked floor, the routine stores her Y speed's
  high byte (2) and then calls its own address (a JSR to itself) where Richter's twin plays the landing's sound. It never
  returns: the original game stops there for good.
- Native now: as the record has it: the store, then an endless loop (`player/maria_hurt.c`, `hurt_held_landing`).
- Proposed: store the speed and return, so the frame ends and the game goes on (the loop deleted).
- Status: proposed, not applied. Awaiting Jeff.
