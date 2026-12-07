/*
 * stage7_chain.c: stage 7's chain (the record's stage07_more_c.c, stage07_calls_c.c and leaf_c.c, sectors 0BFD and 0BFE): the head
 * (kind $40), its nine links (kind $41) and its shot (kind $42) are the chain of object/chain.c, with stage 7's look.
 */
#include "object/chain.h"
#include "object/stage7.h"

/* Stage 7's chain: the trail at rest at $80, links of kind $41, a shot of kind $C2, sound $B0 when beaten and when it lashes, and
   frame $78 collapsed; its links keep their records' hit boxes; its shot does not look for its head's kind. */
static const ChainLook stage7_chain = {
    .tables = OBJECT_TABLES_STAGE7,
    .angle_offset = 0x80,
    .link_kind = 0x41,
    .shot_kind = 0xC2,
    .beaten_sound = 0xB0,
    .lash_sound = 0xB0,
    .collapsed_frame = 0x78,
    .link_hitbox = 0,
    .head_kind = 0,
};

/* Kind $40: the head (chain_head). */
void stage7_kind_40(unsigned slot)
{
    chain_head(slot, &stage7_chain);
}

/* Kind $41: a link (chain_link). */
void stage7_kind_41(unsigned slot)
{
    chain_link(slot, &stage7_chain);
}

/* Kind $42: the shot (chain_shot). */
void stage7_kind_42(unsigned slot)
{
    chain_shot(slot, &stage7_chain);
}
