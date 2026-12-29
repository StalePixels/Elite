/* What one pass of the rules does to the place and the turn of things, for the
 * view, which shows a part of the next pass between two passes. move.c does it.
 *
 * Take f = pass_step / pass_length. These are the changes of a whole pass, with
 * signs, and the view adds f times each. All rates are those of now: my_roll,
 * my_pitch and my_speed are those of the last pass, and the high bytes of
 * rate_roll, rate_pitch and rate_speed are those of the next.
 *
 * R = roll and P = pitch are signed: bit 7 is the sign, the rest the size, 0 to
 * 15. S = speed, 0 to 31. x is right, y up, z in front.
 *
 * 1. Our turn, for the position of each ship, the sun, the planet and the
 *    station, one line after the other, each with the results of those before:
 *
 *        z -= y * P / 256
 *        x -= y * 2 * R / 256
 *        y += x * 2 * R / 256
 *        y += z * P / 256
 *
 *    Then z -= 2 * (S + 1). A coordinate is 24 bits, coord_t.
 *
 * 2. Our turn, for each direction of a ship: nose, roof and side. The sizes are
 *    0 to 127, in the high bytes. p is half of P without its fraction:
 *
 *        z -= y * p / 128
 *        x -= y * R / 128
 *        y += x * R / 128
 *        y += z * p / 128
 *
 *    This is the same turn as in 1. The sun and the planet have no direction.
 *
 * 3. The ship's own turn, for each of the three axes of its directions. Its
 *    rate r is 12 when s->roll has bit 7 or its low 4 bits are not 0, else 0.
 *    Its rate q is 8 by s->pitch in the same way. Bit 6 of s->roll or s->pitch
 *    makes the rate negative. (For a counter that ends in this pass, bit 6 is
 *    looked at after it went down by 1.)
 *
 *        nose -= roof * q / 128
 *        side -= roof * r / 128
 *        roof += side * r / 128
 *        roof += nose * q / 128
 *
 * 4. The ship's speed takes s->accel, and stays from 0 to its highest.
 *
 * 5. The ship moves along its nose, the one of after 2 and 3:
 *
 *        position += nose * (s->speed & 63) / 64
 *
 *    with the size of the step rounded up to a whole number.
 *
 * What the view can not see before the pass: a ship that thinks sets roll,
 * pitch and accel new at the start of its pass, each fourth pass (a missile in
 * each). The error is at most that of one pass and is gone at the join.
 *
 * Ships with SHIP_HIT or SHIP_BURNS do not move at all: 1 to 5 are not done.
 * The station (slot 0) moves in the same way as a ship. In witchspace the sun
 * and the planet do not move.
 *
 * After the pass, the roof is made square to the nose, and the directions get
 * their length again. That is a change of 1 or 2 of 127 and not for the view.
 *
 * The stars of the view move with S, R and P too: docs/map.md, "Stardust".
 */
#ifndef FLIGHT_MOTION_H
#define FLIGHT_MOTION_H

#define MOTION_OWN_ROLL 12      /* of 128, a ship's own turn in a pass */
#define MOTION_OWN_PITCH 8

#endif
