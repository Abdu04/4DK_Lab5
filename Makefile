CC = gcc
CFLAGS = -O2 -Wall

SOURCES = main.c experiments.c sender.c receiver.c mac.c channel.c output.c \
	cleanup.c simlib.c
HEADERS = main.h experiments.h sender.h receiver.h mac.h channel.h output.h \
	cleanup.h simlib.h simparameters.h trace.h

arq_mac_sim: $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -o arq_mac_sim $(SOURCES) -lm

# Run every experiment, then draw the plots.
run: arq_mac_sim
	./arq_mac_sim
	python3 plot_results.py

clean:
	rm -f arq_mac_sim
