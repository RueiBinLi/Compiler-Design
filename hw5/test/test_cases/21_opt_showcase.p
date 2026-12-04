//&S-
//&T-
//&D-

// Exercises every optimization enabled by `-O`.
// The expected output is identical with and without the optimizer.
optShowcase;

var SCALE: 8;
var DEBUG: false;
var total: integer;

square(x: integer): integer
begin
    return x * x;
    print 999;              // unreachable: removed after `return`
end
end

begin

var i: integer;
var acc: integer;
acc := 0;

for i := 0 to 50 do
begin
    // SCALE is propagated, `* 8` becomes `slli 3`, `(2 * 3 - 6)` folds to 0
    acc := acc + i * SCALE + (2 * 3 - 6);
    if DEBUG then           // constant condition: branch removed
    begin
        print i;
    end
    end if
end
end do
print acc;

total := square(SCALE * 4 + 1) * 1 + 0;   // folded to square(33)
print total;

while DEBUG do              // `while false`: loop removed
begin
    print 0;
end
end do

print (10 + 2) * 3 mod 7;   // folded to 1
print -(5 - 8);             // folded to 3

if SCALE > 4 then
begin
    print 1;
end
else
begin
    print 0;
end
end if

end
end
