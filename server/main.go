// The server that brings the players of TerranDomain together over the internet (internal/meet), by itself. The public one is
// part of FoxDen/core's netplay server, which has the same code.
package main

import (
	"flag"
	"log"
	"net"
	"net/http"
	"time"

	"terrandomain/server/internal/meet"
)

func main() {
	l := meet.Usual
	listen := flag.String("listen", ":33335", "the address and UDP port for the game's programs")
	web := flag.String("web", "", "the address and TCP port for browsers' WebSockets, behind a proxy with TLS that sets X-Real-IP (empty: none)")
	flag.IntVar(&l.Games, "games", l.Games, "the most games at once")
	flag.Parse()
	address, err := net.ResolveUDPAddr("udp", *listen)
	if err != nil {
		log.Fatal(err)
	}
	socket, err := net.ListenUDP("udp", address)
	if err != nil {
		log.Fatal(err)
	}
	s := meet.New(l)
	if *web != "" {
		server := &http.Server{Addr: *web, Handler: s, ReadHeaderTimeout: 10 * time.Second}
		go func() { log.Fatal(server.ListenAndServe()) }()
		log.Printf("listening on %s (WebSocket)", *web)
	}
	log.Printf("listening on %v (UDP)", socket.LocalAddr())
	log.Fatal(s.ServeUDP(socket))
}
