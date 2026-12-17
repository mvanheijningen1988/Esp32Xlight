from SCons.Script import DefaultEnvironment

env = DefaultEnvironment()

# espota's debugmodus logt anders ook het OTA-wachtwoord.
env["UPLOADERFLAGS"] = [
    flag for flag in env["UPLOADERFLAGS"] if flag != "--debug"
]
