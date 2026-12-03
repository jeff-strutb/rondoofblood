/*
 * stage8_chain.c: stage 8's chain (the record's stage08_calls_c.c, stage08_more_c.c and leaf_c.c, sectors 0D5B and 0D5C): the head
 * (kind $22), its nine links (kind $23) and its shot (kind $24) are the chain of object/chain.c, with stage 8's look.
 */
#include "object/chain.h"
#include "object/stage8.h"

/* Stage 8's chain: the trail at rest at $70, links of kind $23, a shot of kind $A4, no sound when beaten (State4WhenHit0D5B), sound
   $C3 when it lashes (AimChainAfterWait0D5B), frame $06 collapsed; its links' hit box is $82 (StartWithHitBox82_0D5B); its shot
   breaks unless its head is kind $22 (BreakUnlessLeaderAlive0D5C). */
static const ChainLook stage8_chain = {
    .overlay = OVERLAY_SECTOR_0D59,
    .angle_offset = 0x70,
    .link_kind = 0x23,
    .shot_kind = 0xA4,
    .beaten_sound = 0,
    .lash_sound = 0xC3,
    .collapsed_frame = 0x06,
    .link_hitbox = 0x82,
    .head_kind = 0x22,
};

/* Kind $22: the head (chain_head). */
void stage8_kind_22(unsigned slot)
{
    chain_head(slot, &stage8_chain);
}

/* Kind $23: a link (chain_link). */
void stage8_kind_23(unsigned slot)
{
    chain_link(slot, &stage8_chain);
}

/* Kind $24: the shot (chain_shot). */
void stage8_kind_24(unsigned slot)
{
    chain_shot(slot, &stage8_chain);
}
