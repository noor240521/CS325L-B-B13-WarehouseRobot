import csv

data = []
with open("deadlock_results.csv") as f:
    for row in csv.DictReader(f):
        data.append((int(row["ROBOTS"]),
                     float(row["AVERAGE_RESOLUTION_TIME_MS"])))

W, H = 700, 450
left, right, top, bottom = 90, 40, 50, 80
plot_w, plot_h = W-left-right, H-top-bottom

max_y = max(y for x, y in data) * 1.2 or 1

points = []
for x, y in data:
    px = left + (x-2)/8 * plot_w
    py = top + plot_h - y/max_y * plot_h
    points.append((px, py))

svg = [
    f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}">',
    '<rect width="100%" height="100%" fill="white"/>',
    f'<path d="M{left},{top} V{top+plot_h} H{left+plot_w}" stroke="black" fill="none"/>',
    f'<text x="{W/2}" y="25" text-anchor="middle" font-size="18">Deadlock Recovery Simulation</text>',
    f'<text x="{W/2}" y="{H-15}" text-anchor="middle">Number of Robots</text>',
    f'<text x="20" y="{H/2}" transform="rotate(-90 20 {H/2})" text-anchor="middle">Time (ms)</text>',
]

for i, (x, y) in enumerate(points):
    svg.append(f'<circle cx="{x}" cy="{y}" r="5" fill="blue"/>')
    svg.append(f'<text x="{x}" y="{y-10}" text-anchor="middle" font-size="11">{data[i][1]:.6f}</text>')

svg.append('<polyline points="' + ' '.join(f'{x},{y}' for x,y in points) + '" fill="none" stroke="blue" stroke-width="2"/>')
svg.append('</svg>')

with open("deadlock_graph.svg", "w") as f:
    f.write("\n".join(svg))

print("Graph generated: deadlock_graph.svg")
