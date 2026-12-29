# Hardware out of the loop: Linux's platform, with every node of the vehicle, and each on the simulated board here.
.PHONY: all model nodes clean

all model nodes clean:
	@$(MAKE) --no-print-directory -C ../linux BOARDS=hootl NODES='$$(ALL_NODES)' $@
