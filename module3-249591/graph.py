
import csv
import matplotlib.pyplot as plt

algorithms = []
utilization = []
fragmentation = []

with open("output/experiment.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        algorithms.append(row["Algorithm"])
        utilization.append(float(row["Utilization"]))
        fragmentation.append(float(row["Fragmentation"]))

x = range(len(algorithms))

plt.figure(figsize=(8, 5))

plt.bar(x, utilization, width=0.4, label="Utilization")
plt.bar(x, fragmentation, width=0.4,
        bottom=utilization, label="Fragmentation")

plt.xticks(x, algorithms)
plt.ylabel("Percentage (%)")
plt.title("First-Fit vs Best-Fit Experiment")
plt.ylim(0, 110)
plt.legend()
plt.tight_layout()

plt.savefig("output/experiment_graph.png")
plt.show()
