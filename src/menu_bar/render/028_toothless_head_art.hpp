#pragma once
// Toothless' head, hand-inked: the line art of design/ToothlessHead.html in
// the design's own coordinates (a 632 x 560 canvas), kept as drawing commands
// (see DrawToothlessHead, which turns them into geometries once). Only the
// head's lines are here: its eyes are the dragon's eyes (see DrawEye), drawn
// in the two sockets.

// One drawing command of a path: 'M' (move to: x, y), 'L' (line to: x, y),
// 'Q' (quadratic curve: control x, y, end x, y), 'C' (cubic curve: two
// controls, end) or 'Z' (close).
struct HeadCmd {
    char op;
    float v[6];
};

// A path of commands and the width its line has in the design (in its
// coordinates).
struct HeadPath {
    const HeadCmd* cmds;
    int count;
    float width;
};

// A small hand-inked ellipse: middle, half width and height, rotation (rad).
struct HeadDot {
    float x, y, rx, ry, rot;
};

// Where the head sits in the design: the box of its silhouette (its middle
// is the head's middle) and the two eyes' sockets, with the size of one unit
// of an eye's shape in the design's coordinates (so the eye fits its socket
// with room for its wobble).
constexpr float kHeadMinX = 72;
constexpr float kHeadMaxX = 584;
constexpr float kHeadMinY = 40;
constexpr float kHeadMaxY = 482;
constexpr float kHeadMiddleX = (kHeadMinX + kHeadMaxX) / 2;
constexpr float kHeadMiddleY = (kHeadMinY + kHeadMaxY) / 2;
constexpr float kHeadEyeX[2] = {200, 429};
constexpr float kHeadEyeY = 343;
constexpr float kHeadEyeUnit = 1.95f;
// The mark between the eyes, on the forehead's ridge: an ellipse's middle
// and half sizes.
constexpr HeadDot kHeadForeheadMark = {316, 333, 3, 5, 0};

// The head: the horns, the ears, the cheeks, the chin.
constexpr HeadCmd kHeadSilhouette[] = {
    {'M', {112.0f, 327.0f}},
    {'C', {103.0f, 281.0f, 109.0f, 222.0f, 128.0f, 167.0f}},
    {'C', {146.0f, 116.0f, 178.0f, 70.0f, 211.0f, 51.0f}},
    {'C', {230.0f, 40.0f, 243.0f, 42.0f, 237.0f, 66.0f}},
    {'L', {235.0f, 76.0f}}, {'Q', {244.0f, 78.0f, 235.0f, 87.0f}},
    {'Q', {242.0f, 91.0f, 231.0f, 99.0f}},
    {'Q', {239.0f, 104.0f, 227.0f, 112.0f}},
    {'Q', {234.0f, 119.0f, 223.0f, 126.0f}}, {'L', {216.0f, 168.0f}},
    {'Q', {208.0f, 173.0f, 198.0f, 176.0f}},
    {'C', {226.0f, 169.0f, 247.0f, 165.0f, 263.0f, 156.0f}},
    {'C', {275.0f, 145.0f, 288.0f, 121.0f, 301.0f, 105.0f}},
    {'C', {316.0f, 91.0f, 308.0f, 133.0f, 307.0f, 150.0f}},
    {'Q', {306.0f, 159.0f, 315.0f, 159.0f}}, {'L', {324.0f, 147.0f}},
    {'L', {331.0f, 159.0f}}, {'Q', {340.0f, 161.0f, 348.0f, 156.0f}},
    {'C', {351.0f, 133.0f, 353.0f, 99.0f, 369.0f, 108.0f}},
    {'C', {395.0f, 122.0f, 405.0f, 151.0f, 413.0f, 170.0f}},
    {'C', {427.0f, 178.0f, 441.0f, 186.0f, 455.0f, 194.0f}},
    {'C', {446.0f, 188.0f, 440.0f, 183.0f, 438.0f, 174.0f}},
    {'L', {441.0f, 128.0f}}, {'Q', {434.0f, 120.0f, 442.0f, 115.0f}},
    {'Q', {434.0f, 108.0f, 444.0f, 102.0f}},
    {'Q', {437.0f, 95.0f, 447.0f, 89.0f}},
    {'Q', {440.0f, 81.0f, 451.0f, 76.0f}},
    {'C', {447.0f, 52.0f, 458.0f, 52.0f, 475.0f, 60.0f}},
    {'C', {511.0f, 78.0f, 532.0f, 125.0f, 540.0f, 178.0f}},
    {'C', {547.0f, 229.0f, 531.0f, 278.0f, 520.0f, 323.0f}},
    {'C', {541.0f, 296.0f, 552.0f, 274.0f, 566.0f, 277.0f}},
    {'C', {583.0f, 280.0f, 584.0f, 304.0f, 575.0f, 333.0f}},
    {'C', {565.0f, 368.0f, 543.0f, 393.0f, 521.0f, 408.0f}},
    {'C', {512.0f, 434.0f, 492.0f, 449.0f, 461.0f, 459.0f}},
    {'C', {415.0f, 474.0f, 352.0f, 481.0f, 296.0f, 482.0f}},
    {'C', {235.0f, 477.0f, 183.0f, 465.0f, 148.0f, 445.0f}},
    {'C', {125.0f, 431.0f, 111.0f, 412.0f, 104.0f, 387.0f}},
    {'C', {86.0f, 374.0f, 75.0f, 356.0f, 72.0f, 329.0f}},
    {'C', {69.0f, 304.0f, 75.0f, 280.0f, 87.0f, 276.0f}},
    {'C', {98.0f, 272.0f, 105.0f, 294.0f, 112.0f, 327.0f}}, {'Z', {}},
};

// The sockets of the eyes (left, right).
constexpr HeadCmd kHeadLeftSocket[] = {
    {'M', {149.0f, 347.0f}},
    {'C', {149.0f, 315.0f, 176.0f, 291.0f, 205.0f, 293.0f}},
    {'C', {232.0f, 295.0f, 250.0f, 316.0f, 251.0f, 343.0f}},
    {'C', {252.0f, 370.0f, 236.0f, 390.0f, 211.0f, 393.0f}},
    {'C', {183.0f, 396.0f, 155.0f, 385.0f, 149.0f, 363.0f}}, {'Z', {}},
};
constexpr HeadCmd kHeadRightSocket[] = {
    {'M', {382.0f, 342.0f}},
    {'C', {384.0f, 313.0f, 405.0f, 293.0f, 432.0f, 294.0f}},
    {'C', {459.0f, 295.0f, 477.0f, 316.0f, 478.0f, 344.0f}},
    {'C', {479.0f, 370.0f, 461.0f, 390.0f, 435.0f, 393.0f}},
    {'C', {408.0f, 396.0f, 383.0f, 386.0f, 379.0f, 364.0f}}, {'Z', {}},
};

// The cheek fins, low on each side.
constexpr HeadCmd kHeadFin0[] = {
    {'M', {108.0f, 382.0f}},
    {'C', {93.0f, 378.0f, 82.0f, 379.0f, 84.0f, 391.0f}},
    {'C', {91.0f, 409.0f, 110.0f, 422.0f, 132.0f, 420.0f}},
};
constexpr HeadCmd kHeadFin1[] = {
    {'M', {500.0f, 404.0f}},
    {'C', {519.0f, 399.0f, 539.0f, 400.0f, 544.0f, 410.0f}},
    {'C', {544.0f, 421.0f, 523.0f, 435.0f, 497.0f, 433.0f}},
};
constexpr HeadPath kHeadFins[] = {
    {kHeadFin0, (int)std::size(kHeadFin0), 4.0f},
    {kHeadFin1, (int)std::size(kHeadFin1), 4.0f},
};

// The horns' inner lines and the lines of the ears.
constexpr HeadCmd kHeadHorn0[] = {
    {'M', {119.0f, 249.0f}},
    {'C', {125.0f, 188.0f, 150.0f, 112.0f, 194.0f, 76.0f}},
    {'C', {210.0f, 63.0f, 228.0f, 52.0f, 235.0f, 58.0f}},
};
constexpr HeadCmd kHeadHorn1[] = {
    {'M', {523.0f, 258.0f}},
    {'C', {525.0f, 193.0f, 503.0f, 116.0f, 469.0f, 77.0f}},
    {'C', {458.0f, 65.0f, 449.0f, 62.0f, 449.0f, 65.0f}},
};
constexpr HeadCmd kHeadHorn2[] = {
    {'M', {207.0f, 176.0f}},
    {'C', {220.0f, 172.0f, 233.0f, 168.0f, 242.0f, 166.0f}},
};
constexpr HeadCmd kHeadHorn3[] = {
    {'M', {413.0f, 170.0f}},
    {'C', {426.0f, 177.0f, 439.0f, 187.0f, 451.0f, 195.0f}},
};
constexpr HeadCmd kHeadHorn4[] = {
    {'M', {119.0f, 246.0f}},
    {'C', {112.0f, 279.0f, 110.0f, 304.0f, 112.0f, 329.0f}},
};
constexpr HeadCmd kHeadHorn5[] = {
    {'M', {523.0f, 254.0f}},
    {'C', {527.0f, 280.0f, 524.0f, 303.0f, 520.0f, 326.0f}},
};
constexpr HeadPath kHeadHorns[] = {
    {kHeadHorn0, (int)std::size(kHeadHorn0), 2.3f},
    {kHeadHorn1, (int)std::size(kHeadHorn1), 2.3f},
    {kHeadHorn2, (int)std::size(kHeadHorn2), 2.2f},
    {kHeadHorn3, (int)std::size(kHeadHorn3), 2.2f},
    {kHeadHorn4, (int)std::size(kHeadHorn4), 1.8f},
    {kHeadHorn5, (int)std::size(kHeadHorn5), 1.8f},
};

// The forehead's ridge and its diamonds.
constexpr HeadCmd kHeadRidge0[] = {
    {'M', {318.0f, 155.0f}},
    {'C', {309.0f, 169.0f, 308.0f, 183.0f, 315.0f, 194.0f}},
    {'C', {308.0f, 205.0f, 308.0f, 217.0f, 315.0f, 230.0f}},
    {'C', {308.0f, 241.0f, 308.0f, 253.0f, 315.0f, 265.0f}},
    {'C', {309.0f, 275.0f, 309.0f, 287.0f, 315.0f, 298.0f}},
};
constexpr HeadCmd kHeadRidge1[] = {
    {'M', {319.0f, 156.0f}},
    {'C', {326.0f, 169.0f, 325.0f, 182.0f, 318.0f, 194.0f}},
    {'C', {326.0f, 206.0f, 325.0f, 219.0f, 318.0f, 230.0f}},
    {'C', {326.0f, 242.0f, 325.0f, 254.0f, 318.0f, 265.0f}},
    {'C', {325.0f, 277.0f, 324.0f, 288.0f, 317.0f, 298.0f}},
};
constexpr HeadCmd kHeadRidge2[] = {
    {'M', {318.0f, 156.0f}}, {'L', {311.0f, 177.0f}}, {'L', {318.0f, 194.0f}},
    {'L', {326.0f, 176.0f}}, {'Z', {}},
};
constexpr HeadCmd kHeadRidge3[] = {
    {'M', {315.0f, 195.0f}}, {'L', {309.0f, 211.0f}}, {'L', {318.0f, 230.0f}},
    {'L', {326.0f, 211.0f}}, {'Z', {}},
};
constexpr HeadCmd kHeadRidge4[] = {
    {'M', {315.0f, 231.0f}}, {'L', {310.0f, 247.0f}}, {'L', {318.0f, 265.0f}},
    {'L', {326.0f, 247.0f}}, {'Z', {}},
};
constexpr HeadCmd kHeadRidge5[] = {
    {'M', {315.0f, 267.0f}}, {'L', {311.0f, 282.0f}}, {'L', {317.0f, 298.0f}},
    {'L', {324.0f, 282.0f}}, {'Z', {}},
};
constexpr HeadCmd kHeadRidge6[] = {
    {'M', {302.0f, 311.0f}},
    {'C', {300.0f, 319.0f, 301.0f, 328.0f, 304.0f, 336.0f}},
};
constexpr HeadPath kHeadRidges[] = {
    {kHeadRidge0, (int)std::size(kHeadRidge0), 2.2f},
    {kHeadRidge1, (int)std::size(kHeadRidge1), 2.2f},
    {kHeadRidge2, (int)std::size(kHeadRidge2), 2.2f},
    {kHeadRidge3, (int)std::size(kHeadRidge3), 2.2f},
    {kHeadRidge4, (int)std::size(kHeadRidge4), 2.2f},
    {kHeadRidge5, (int)std::size(kHeadRidge5), 2.2f},
    {kHeadRidge6, (int)std::size(kHeadRidge6), 2.0f},
};

// The lower lids' creases.
constexpr HeadCmd kHeadCrease0[] = {
    {'M', {151.0f, 355.0f}},
    {'C', {158.0f, 385.0f, 190.0f, 391.0f, 222.0f, 384.0f}},
    {'C', {239.0f, 380.0f, 247.0f, 369.0f, 249.0f, 356.0f}},
};
constexpr HeadCmd kHeadCrease1[] = {
    {'M', {380.0f, 356.0f}},
    {'C', {387.0f, 384.0f, 418.0f, 391.0f, 450.0f, 383.0f}},
    {'C', {467.0f, 379.0f, 475.0f, 367.0f, 477.0f, 355.0f}},
};
constexpr HeadPath kHeadCreases[] = {
    {kHeadCrease0, (int)std::size(kHeadCrease0), 2.0f},
    {kHeadCrease1, (int)std::size(kHeadCrease1), 2.0f},
};

// The brows.
constexpr HeadCmd kHeadBrow0[] = {
    {'M', {155.0f, 310.0f}},
    {'C', {178.0f, 282.0f, 214.0f, 280.0f, 241.0f, 300.0f}},
};
constexpr HeadCmd kHeadBrow1[] = {
    {'M', {389.0f, 300.0f}},
    {'C', {414.0f, 280.0f, 449.0f, 282.0f, 471.0f, 309.0f}},
};
constexpr HeadPath kHeadBrows[] = {
    {kHeadBrow0, (int)std::size(kHeadBrow0), 2.0f},
    {kHeadBrow1, (int)std::size(kHeadBrow1), 2.0f},
};

// The muzzle, the smile and the nostrils.
constexpr HeadCmd kHeadMuzzle0[] = {
    {'M', {127.0f, 382.0f}},
    {'C', {145.0f, 405.0f, 180.0f, 422.0f, 218.0f, 434.0f}},
    {'C', {251.0f, 445.0f, 279.0f, 450.0f, 296.0f, 451.0f}},
    {'C', {326.0f, 448.0f, 366.0f, 441.0f, 402.0f, 430.0f}},
    {'C', {444.0f, 418.0f, 477.0f, 400.0f, 493.0f, 381.0f}},
};
constexpr HeadCmd kHeadMuzzle1[] = {
    {'M', {127.0f, 382.0f}}, {'Q', {134.0f, 378.0f, 141.0f, 385.0f}},
};
constexpr HeadCmd kHeadMuzzle2[] = {
    {'M', {486.0f, 385.0f}}, {'Q', {494.0f, 378.0f, 501.0f, 382.0f}},
};
constexpr HeadCmd kHeadMuzzle3[] = {
    {'M', {251.0f, 385.0f}},
    {'C', {246.0f, 395.0f, 248.0f, 406.0f, 258.0f, 413.0f}},
};
constexpr HeadCmd kHeadMuzzle4[] = {
    {'M', {381.0f, 384.0f}},
    {'C', {388.0f, 395.0f, 386.0f, 406.0f, 376.0f, 413.0f}},
};
constexpr HeadCmd kHeadMuzzle5[] = {
    {'M', {257.0f, 414.0f}}, {'Q', {266.0f, 420.0f, 274.0f, 418.0f}},
};
constexpr HeadCmd kHeadMuzzle6[] = {
    {'M', {375.0f, 414.0f}}, {'Q', {365.0f, 420.0f, 357.0f, 418.0f}},
};
constexpr HeadCmd kHeadMuzzle7[] = {
    {'M', {253.0f, 390.0f}},
    {'C', {248.0f, 397.0f, 252.0f, 407.0f, 259.0f, 411.0f}},
};
constexpr HeadCmd kHeadMuzzle8[] = {
    {'M', {378.0f, 390.0f}},
    {'C', {384.0f, 397.0f, 380.0f, 407.0f, 373.0f, 411.0f}},
};
constexpr HeadPath kHeadMuzzles[] = {
    {kHeadMuzzle0, (int)std::size(kHeadMuzzle0), 3.5f},
    {kHeadMuzzle1, (int)std::size(kHeadMuzzle1), 2.2f},
    {kHeadMuzzle2, (int)std::size(kHeadMuzzle2), 2.2f},
    {kHeadMuzzle3, (int)std::size(kHeadMuzzle3), 2.2f},
    {kHeadMuzzle4, (int)std::size(kHeadMuzzle4), 2.2f},
    {kHeadMuzzle5, (int)std::size(kHeadMuzzle5), 1.7f},
    {kHeadMuzzle6, (int)std::size(kHeadMuzzle6), 1.7f},
    {kHeadMuzzle7, (int)std::size(kHeadMuzzle7), 1.8f},
    {kHeadMuzzle8, (int)std::size(kHeadMuzzle8), 1.8f},
};

// The freckles on the muzzle.
constexpr HeadDot kHeadFreckles[] = {
    {281.0f, 350.0f, 5.0f, 8.0f, -0.4f},
    {292.0f, 343.0f, 5.0f, 7.0f, 0.2f},
    {304.0f, 354.0f, 4.0f, 6.0f, 0.2f},
    {322.0f, 351.0f, 5.0f, 7.0f, -0.2f},
    {335.0f, 346.0f, 4.0f, 7.0f, 0.2f},
    {345.0f, 358.0f, 5.0f, 8.0f, 0.5f},
    {269.0f, 367.0f, 4.0f, 6.0f, 0.3f},
    {281.0f, 376.0f, 5.0f, 7.0f, -0.2f},
    {297.0f, 372.0f, 4.0f, 6.0f, 0.2f},
    {315.0f, 378.0f, 4.0f, 6.0f, 0.0f},
    {332.0f, 372.0f, 4.0f, 6.0f, -0.2f},
    {350.0f, 376.0f, 5.0f, 7.0f, 0.3f},
    {361.0f, 365.0f, 4.0f, 6.0f, -0.2f},
    {262.0f, 389.0f, 4.0f, 5.0f, 0.4f},
    {275.0f, 397.0f, 4.0f, 5.0f, -0.3f},
    {289.0f, 403.0f, 4.0f, 5.0f, 0.2f},
    {302.0f, 409.0f, 3.0f, 4.0f, 0.0f},
    {329.0f, 408.0f, 3.0f, 4.0f, 0.0f},
    {343.0f, 402.0f, 4.0f, 5.0f, -0.2f},
    {357.0f, 394.0f, 4.0f, 5.0f, 0.3f},
    {370.0f, 386.0f, 4.0f, 5.0f, -0.3f},
    {223.0f, 386.0f, 4.0f, 5.0f, 0.2f},
    {235.0f, 394.0f, 4.0f, 5.0f, -0.2f},
    {247.0f, 402.0f, 4.0f, 5.0f, 0.2f},
    {385.0f, 400.0f, 4.0f, 5.0f, -0.2f},
    {398.0f, 392.0f, 4.0f, 5.0f, 0.2f},
};

// The small scales on the outer ears.
constexpr HeadDot kHeadScales[] = {
    {82.0f, 286.0f, 4.0f, 5.0f, 0.0f},
    {91.0f, 283.0f, 4.0f, 5.0f, 0.0f},
    {99.0f, 291.0f, 4.0f, 5.0f, 0.0f},
    {85.0f, 299.0f, 4.0f, 5.0f, 0.0f},
    {96.0f, 303.0f, 4.0f, 5.0f, 0.0f},
    {88.0f, 312.0f, 4.0f, 5.0f, 0.0f},
    {101.0f, 315.0f, 4.0f, 5.0f, 0.0f},
    {551.0f, 291.0f, 4.0f, 5.0f, 0.0f},
    {562.0f, 288.0f, 4.0f, 5.0f, 0.0f},
    {570.0f, 299.0f, 4.0f, 5.0f, 0.0f},
    {550.0f, 306.0f, 4.0f, 5.0f, 0.0f},
    {562.0f, 315.0f, 4.0f, 5.0f, 0.0f},
    {548.0f, 323.0f, 4.0f, 5.0f, 0.0f},
    {563.0f, 330.0f, 4.0f, 5.0f, 0.0f},
};
