PIO = pio
UPLOAD = -t upload
ROBOTS = caipora smoker arruela marola

.PHONY: $(ROBOTS) $(ROBOTS:%=%-rc) sensores $(ROBOTS:%=sensores-%) fuego sensores-fuego todos monitor copia limpa

# Firmware AUTO: make caipora | smoker | arruela | marola
$(ROBOTS):
	@echo "Robô Selecionado: $@"
	$(PIO) run -e $@ $(UPLOAD)

# Firmware RC: make caipora-rc | smoker-rc | arruela-rc | marola-rc
$(ROBOTS:%=%-rc):
	@echo "Firmware RC: $(@:-rc=)"
	$(PIO) run -e $(@:-rc=_rc) $(UPLOAD)

# Teste de sensores na bancada: make sensores-<robo>. "make sensores" = Caipora.
sensores: sensores-caipora

$(ROBOTS:%=sensores-%):
	@echo "Teste de Sensores: $(@:sensores-%=%) (bancada)"
	$(PIO) run -e $(@:sensores-%=%)_sensores $(UPLOAD) && $(PIO) device monitor -b 115200

# Só compila todos os envs, sem gravar. -j 2 porque o build paralelo cheio
# esgota a RAM das máquinas da equipe.
todos:
	$(PIO) run -j 2

# Fuego: fora de ROBOTS porque não tem RC (ROBOTS criaria um fuego-rc).
fuego:
	@echo "Robô Selecionado: fuego"
	$(PIO) run -e fuego $(UPLOAD)

sensores-fuego:
	@echo "Teste de Sensores: fuego (bancada)"
	$(PIO) run -e fuego_sensores $(UPLOAD) && $(PIO) device monitor -b 115200

monitor:
	@echo "Monitor Serial (Ctrl+C para sair)"
	$(PIO) device monitor -b 115200

copia:
	@echo "Criando novo repomix"
	npx repomix

limpa:
	rm -rf .pio/build
