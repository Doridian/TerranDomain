// What the port's C++ asks of the page or of Node.
addToLibrary({
    // Host.cpp: ends the program, which the C library only does for its own worker
    HostEndProgram__proxy: "sync",
    HostEndProgram__sig: "vi",
    HostEndProgram: (code: number): void => {
        if (typeof process === "object")
            process.exit(code);
        Module.ended?.(code);
    },
});
