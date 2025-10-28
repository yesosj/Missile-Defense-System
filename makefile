########## Path for uCOS-II core source files #################################
UCOS_SRC=C:\SOFTWARE\uCOS-II\SOURCE

########## Path for uCOS-II WIN32 port source files ###########################
UCOS_PORT_SRC=C:\SOFTWARE\uCOS-II\Ports\80x86\WIN32\VC\src

########## Path for uCOS-II WIN32 example source files ########################
UCOS_PORT_EX=.\

########## Path for uCOS-II include files ####################################
UCOS_INCLUDE=C:\SOFTWARE\uCOS-II\SOURCE  # uCOS-II 헤더 파일 경로 추가

########## Name of Additional Project Files ###################################
KERNEL_SRC=kernel_func.c
TASKS_SRC=main.c RadarScanTask.c ThreatClassifierTask.c FireControlTask.c LaunchPadManagerTask.c LogTask.c

########## Default Build Target ###############################################
all: missile_system

kernel_module: $(KERNEL_SRC)
	@cl -nologo /MD /I$(UCOS_SRC) /I$(UCOS_PORT_SRC) /I$(UCOS_PORT_EX) /I$(UCOS_INCLUDE) $(KERNEL_SRC) $(UCOS_SRC)\ucos_ii.c $(UCOS_PORT_SRC)\pc.c $(UCOS_PORT_SRC)\os_cpu_c.c winmm.lib user32.lib /Fe:kernel_module.exe 

missile_system: $(TASKS_SRC) $(KERNEL_SRC)
	@cl -nologo /MD /I$(UCOS_SRC) /I$(UCOS_PORT_SRC) /I$(UCOS_PORT_EX) /I$(UCOS_INCLUDE) $(TASKS_SRC) $(UCOS_SRC)\ucos_ii.c $(UCOS_PORT_SRC)\pc.c $(UCOS_PORT_SRC)\os_cpu_c.c winmm.lib user32.lib /Fe:missile_system.exe 

clean:
	@if exist *.obj del *.obj
	@if exist *.bak del *.bak
	@if exist *.pdb del *.pdb
	@if exist *.ilk del *.ilk
	@if exist *.log del *.log
	@if exist kernel_module.exe del kernel_module.exe
	@if exist missile_system.exe del missile_system.exe
	@if exist test.exe del test.exe
