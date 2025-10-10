def find_lcm(num1, num2): 
    if num1 > num2: 
        num = num1 
        den = num2 
    else: 
        num = num2 
        den = num1 
    rem = num % den 
    while rem != 0: 
        num = den 
        den = rem 
        rem = num % den 
    gcd = den 
    lcm = int(num1 * num2 / gcd) 
    return lcm 


def tasktable(task, num, lcm):
    timetable = [0] * lcm
    numsl = [task[x][0] * (lcm // task[x][1]) for x in range(len(task))]

    print("\nInstances per task:", numsl)
    print("Initial empty timeline:", timetable)

    if sum(numsl) > lcm:
        print("Not possible to schedule (Total execution exceeds hyperperiod)")
        return 0
    else:
        timeperiods = []
        for i in range(num):
            n = [a for a in range(lcm) if a % task[i][1] == 0]
            timeperiods.append(n)

        for m in range(len(numsl)):
            while numsl[m] > 0:
                for k in range(len(timeperiods[m])):
                    if numsl[m] > 0:
                        if timetable[timeperiods[m][k]] == 0:
                            timetable[timeperiods[m][k]] = m + 1
                            numsl[m] -= 1
                        else:
                            try:
                                for b in range(timeperiods[m][k], timeperiods[m][k+1]):
                                    if numsl[m] > 0 and timetable[b] == 0:
                                        timetable[b] = m + 1
                                        numsl[m] -= 1
                                        break
                            except:
                                if numsl[m] > 0:
                                    timetable[b] = m + 1
                                    numsl[m] -= 1

    print("\nFinal Task Timeline (numeric):", timetable)
    print("Remaining instances per task:", numsl)

    print("\nGantt Chart Representation:")
    print("Time → ", end="")
    for i in range(lcm):
        print(f"{i:3}", end="")
    print("\n       " + "---" * lcm)
    print("Task → ", end="")
    for t in timetable:
        if t == 0:
            print(" - ", end="")
        else:
            print(f" {t} ", end="")
    print("\n")
    return timetable



n = int(input("Enter number of tasks: "))
task = []

print("Enter Execution time and Period of each task (format: Execution,Period)")
for i in range(n):
    while True:
        inp1 = input(f"Task {i+1}: ")
        if inp1.strip() == "":
            print("Input cannot be empty. Try again.")
            continue
        try:
            c, t = map(int, inp1.split(','))
            break
        except ValueError:
            print("Invalid input. Enter two integers separated by a comma (e.g., 50,100).")
    task.append([c, t])

task.sort(key=lambda x: x[1])
print("\nSorted tasks (by period):", task)


num1 = task[0][1] 
num2 = task[1][1]
lcm = find_lcm(num1, num2) 
for i in range(2, len(task)): 
    lcm = find_lcm(lcm, task[i][1]) 
print("\nLCM (Hyperperiod):", lcm)


u = sum([task[i][0] / task[i][1] for i in range(n)])
print("CPU Utilization:", round(u, 3))


if u < 1:
    if u <= (n * ((2**(1/n)) - 1)):
        print("Guaranteed schedulable: Utilization test passed.")
        tasktable(task, n, lcm)
    else:
        print("Possibly schedulable (utilization borderline).")
        tasktable(task, n, lcm)
else:
    print("Scheduling not possible (Utilization > 1).")