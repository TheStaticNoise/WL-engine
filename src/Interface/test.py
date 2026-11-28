import sys

while True:
    x = sys.stdin.readline().rstrip("\n");
    if not x:
        break;
    if x == "[wl engine] ver 1.1.1":
        print("<cmd> <exec> COMPAT </cmd>")
        sys.stdout.flush()
    elif x == "[wl engine] ver 1.1.2":
        print("<cmd> <exec> terminate </cmd>")
        sys.stdout.flush()
    elif x.startswith("<exec>"):
        x = x[len("<exec>"):].strip()
        exec(x)
        sys.stdout.flush()
    else:
        print("<cmd> <exec> terminate </cmd>")
        sys.stdout.flush()
        break
