# SPDX-License-Identifier: MIT
# Copyright (c) 2026 ARH Laboratory
# Author: Alexandru Ulmamei <alexandru.ulmamei@upb.ro>

.PHONY: all csim csynth export hls vivado view view-bd view-impl package deploy run clean

all:
	$(MAKE) hls
	$(MAKE) vivado
	$(MAKE) package

csim:
	./scripts/run_hls.sh csim

csynth:
	./scripts/run_hls.sh csynth

export:
	./scripts/run_hls.sh export

hls:
	./scripts/run_hls.sh all

vivado:
	./scripts/run_vivado.sh

view:
	./scripts/view_vivado.sh "$(VIEW)"

view-bd:
	./scripts/view_vivado.sh bd

view-impl:
	./scripts/view_vivado.sh impl

package:
	./scripts/package_overlay.sh

deploy:
	@if [ -z "$(TARGET)" ]; then \
		echo "Usage: make deploy TARGET=board-ip-or-dns [REMOTE_DIR=/home/xilinx/jupyter_notebooks/lab01_bringup]"; \
		exit 1; \
	fi
	./scripts/deploy_to_pynq.sh "$(TARGET)" "$(REMOTE_DIR)"

run:
	@if [ -z "$(TARGET)" ]; then \
		echo "Usage: make run TARGET=board-ip-or-dns [REMOTE_DIR=/home/xilinx/jupyter_notebooks/lab01_bringup] [PY_SCRIPT=lab01_bringup.py]"; \
		exit 1; \
	fi
	./scripts/run_on_pynq.sh "$(TARGET)" "$(REMOTE_DIR)" "$(PY_SCRIPT)"

clean:
	rm -rf hls/build hls/affine_accel_hls affine_accel_hls vivado/build overlay/*.bit overlay/*.hwh
