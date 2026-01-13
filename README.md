Hi!

This is the fifth version of optimization) Starting with a simple CCL without DSU and with unordered_map. Then adding
smallVector and loop unrolling to immediately see a few pixels and then fix everything at once, and many more.
You can't see the code as super beautiful, but I emphasized the point "3) The program must work as fast as possible."
and the time starts to end.\
Started at ~244 ms. Now my record is on M2 with g++ 14.2.0 ~26 ms\
UPD: with additional gcc flags it works ~22 ms\
But anyway, it was interesting to learn new algorithms)

P.S.: your straight lines on the mask have a color that is 1 tone brighter than the other lines)
So "if (mask[i])" happened to be replaced with "if (mask[i] == 255)"
