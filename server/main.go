// The server that brings the players of TerranDomain together over the internet (docs/NETWORK.md, "Over the internet"): a
// list of open games, the addresses by which two players try to reach each other, and the way through here if they can't.
package main

import (
	"flag"
	"log"
	"net"
	"time"
)

func main() {
	listen := flag.String("listen", ":33335", "the address and UDP port for the game's programs")
	games := flag.Int("games", usualLimits.games, "the most games at once")
	flag.Parse()
	address, err := net.ResolveUDPAddr("udp", *listen)
	if err != nil {
		log.Fatal(err)
	}
	socket, err := net.ListenUDP("udp", address)
	if err != nil {
		log.Fatal(err)
	}
	l := usualLimits
	l.games = *games
	s := newServer(l)
	go func() {
		for range time.Tick(5 * time.Second) {
			s.tidy()
		}
	}()
	log.Printf("listening on %v (UDP)", socket.LocalAddr())
	log.Fatal(s.serveUDP(socket))
}
