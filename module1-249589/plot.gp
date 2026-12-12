set terminal png size 800,500
set output "graph.png"
set title "Round Robin vs Priority: average waiting time"
set xlabel "Number of orders"
set ylabel "Average waiting time (time units)"
set key left top
plot "results.txt" every ::1 using 1:2 with linespoints title "Round Robin", \
     "results.txt" every ::1 using 1:3 with linespoints title "Priority"
