# Follow me: tests the rule that learns the push length, against a simple model of the tracks.
# Sequential engagements: the person jumps to a new spot 14 times; counts pushes per engagement and losses.
# "lin" is the old rule (push = gain x distance), "dd" the one in the robot (start-up time + gain x distance).
import random
def sign(v): return 1 if v > 0 else -1
def sim(rate, dead, law, seed=1, noise=0.03):
    random.seed(seed)
    gain, dd = 1.0, 25.0
    tot = lost = fails = 0; worst = 0
    for k in range(14):
        x = random.choice([-1, 1]) * random.uniform(0.25, 0.9)
        n = 0
        while abs(x) > 0.18 and n < 10:
            if law == 'lin':  ms = gain * abs(x) * 150
            else:             ms = dd + gain * abs(x) * 120
            ms = min(250, max(25, ms))
            moved = rate * max(0, ms - dead) / 1000.0
            nx = x - sign(x) * moved + random.uniform(-noise, noise)
            n += 1
            if abs(nx) > 1.0:              # turned past the edge: look back, push less
                lost += 1; gain = max(0.3, gain * 0.7); nx = sign(nx) * 0.7
            done = (x - nx) / x
            if law == 'lin':
                gain *= min(1.4, max(0.6, 0.8 / max(done, 0.2)))
            else:
                if done < 0.15: dd = min(150, dd + 15)            # nothing moved: the dead time is longer
                else:
                    live = ms - dd
                    if done > 1.3 and live < 25: dd = max(0, dd - 10)
                    gain *= min(1.3, max(0.7, 0.8 / done))
            gain = min(3.0, max(0.3, gain))
            x = nx
        if k >= 4: tot += n; worst = max(worst, n); fails += abs(x) > 0.18     # after the first 4 engagements
    return tot / 10.0, worst, lost, fails, gain, dd
print('rate dead | lin: avg worst lost fail gain | dead-law: avg worst lost fail gain dd')
for rate in [3, 6, 10, 16]:
    for dead in [0, 30, 60, 100]:
        a = sim(rate, dead, 'lin'); b = sim(rate, dead, 'dd')
        print(f'{rate:4} {dead:4} | {a[0]:.1f} {a[1]:2} {a[2]:2} {a[3]:2} {a[4]:.2f} | {b[0]:.1f} {b[1]:2} {b[2]:2} {b[3]:2} {b[4]:.2f} {b[5]:.0f}')
