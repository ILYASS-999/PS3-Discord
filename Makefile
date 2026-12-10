TARGET      := PS3_Discord
BUILD       := build
SOURCES     := source
INCLUDES    := include
LIBS        := -lnet -lio -lsysmodule -lm

TITLE       := PS3 Discord RPC
APPID       := PS3DRPC01
CONTENTID   := UP0001-PS3DRPC01_00-0000000000000000
ICON0       := pkg/ICON0.PNG
PIC1        := pkg/PIC1.PNG
SFO         := pkg/PARAM.SFO

include $(PSL1GHT)/ppu_rules
