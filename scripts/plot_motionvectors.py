import plotly.graph_objects as go

MV_DECODE_TABLE = []
for x in range(-9, 10):
    for y in range(-9, 10):
        MV_DECODE_TABLE.append((x,y))
MV_DECODE_TABLE.sort(key = lambda p: p[0]**2 + p[1]**2)

fig = go.Figure()

groups = [
    ("00b (2b): idx 0", range(0, 1), "black", 12, True),
    ("01b+3b (5b): idx 1-8", range(1, 9), "crimson", 11, True),
    ("10b+5b (7b): idx 9-40", range(9, 41), "darkorange", 10, True),
    ("11b+8b (10b): idx 41-296", range(41, 297), "royalblue", 8, False),
]

for name, idx_range, color, size, show_labels in groups:
    xs = [MV_DECODE_TABLE[i][0] for i in idx_range]
    ys = [MV_DECODE_TABLE[i][1] for i in idx_range]
    labels = [str(i) for i in idx_range] if show_labels else None
    hovers = [
        f"idx={i} | dx={MV_DECODE_TABLE[i][0]}, dy={MV_DECODE_TABLE[i][1]}"
        for i in idx_range
    ]
    fig.add_trace(
        go.Scatter(
            x=xs,
            y=ys,
            mode="markers+text" if show_labels else "markers",
            name=name,
            text=labels,
            textposition="middle center",
            textfont=dict(size=8),
            marker=dict(size=size, color=color),
            hovertext=hovers,
            hoverinfo="text",
        )
    )

fig.update_layout(
    title="2-Bit Prefix Motion Vector Ranges (297 Entries, Indices 0-296)",
    xaxis_title="dx",
    yaxis_title="dy",
    xaxis=dict(range=[-10, 10], dtick=1, scaleanchor="y", scaleratio=1, zeroline=True),
    yaxis=dict(range=[-10, 10], dtick=1, zeroline=True),
    width=700,
    height=700,
    template="plotly_white",
)

fig.show()

i = 0
for p in MV_DECODE_TABLE:
    print(f'{{{p[0]},{p[1]}}}', end=', ')
    i += 1
    if i >= 297:
        break