include build/Makefile

flatten_consumer_dts:
	for i in `find kernel/  -maxdepth 4 -name "*.dtb"` ;  do \
	  s=`basename $$i .dtb`.dts ; \
	  d=`dirname $$i`; \
	  rm -f $$d/$$s ; \
	  dtc -O dts $$i > $$d/$$s ; \
	done

