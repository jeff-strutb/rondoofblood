# Departures from the record

Places where the record does something that is plainly a bug (a hang, a freeze, a crash, an endless loop, a read of garbage)
and the native port does not reproduce it. Each entry has its evidence. Where it is unclear whether the record's behaviour is a
bug or intended, the port keeps the record's behaviour and the question goes to Jeff.

Jeff, 2026-12-02: "Don't reproduce bugs."

## 1. Maria's held landing froze the game (applied)

- Routines: MariaHurtHeldLanding 01DF:5F7 (src/rondo/object/maria_hurt.c:835-851) and MariaHurtHeldLandingFeet 01DF:601
  (maria_hurt.c:861-875).
- Record: when Maria is hit with the hold (bit 5) and the knock lands her on a marked floor, the routine stores her Y speed's
  high byte (2) and then does `JSR $B5F7`, a call to its own address, where Richter's twin plays the landing's sound. Each
  round pushes another return address and never returns; the BRA after it is never reached. The original game stops there.
- Native: the store of the Y speed's high byte (2), then the frame ends (`hurt_held_landing`, player/maria_hurt.c).
- Status: applied.
