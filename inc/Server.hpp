/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cycolonn <cycolonn@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:02:59 by cycolonn          #+#    #+#             */
/*   Updated: 2026/12/07 17:59:50 by cycolonn         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "Channel.hpp"
#include "CommandHandler.hpp"
#include "colors.hpp"

#include <poll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <stdexcept>
#include <cstring>
#include <cstdlib>
#include <cctype>

#include <vector>
#include <map>
#include <unistd.h>
#include <iostream>

class Server
{
	public:

		Server();
		Server(int port, const std::string& password);
		Server(const Server &src);
		~Server();

		Server& operator=(const Server &rhs);

		void init();
		void run();

		typedef std::map<int, Client*>::iterator client_iterator;
		typedef std::vector<struct pollfd>::iterator pollfd_iterator;
		typedef std::map<std::string, Channel*>::iterator channel_iterator;
 
		std::string getPassword() const;
		Client* getClientByFd(int fd);
		Client* getClientByNickName(const std::string &nickname);
		Channel* getChannel(const std::string& name);

		bool isValideNickname(std::string nickname);
		bool isNickInUse(std::string nickname);

		void createChannel(const std::string& name, Client* creator);
		void removeEmptyChan(const std::string& name);
		void removeFromChannels(int fd, Client *client,const std::string& reason);

		void broadcastToChannels(int fd, Client *client, const std::string &oldNick, const std::string &newNick);

		void disconnectClient(int fd, Client *client, const std::string &reason);

		private:

		int _port;
		int _serverFd;
		std::string _password;

		std::vector<struct pollfd> _pollFds;
		std::map<int, Client*> _clients;
		std::map<std::string, Channel*> _channels;
		CommandHandler _cmdHandler;
		
		void createSocket();
		void setSocket();
		void bindSocket();
		void addPollFds(int fd);
		void setPollEvents();

		void acceptNewClient();
		int receiveFromClient(int fd, Client *client);
		int sendToClient(int fd, Client *client);	
		bool isConnectedClient(int fd);

		void closeClientsMap();
		void closeChannelsMap();
		void closeFds(); 
		void unplugClient(int fd);
		void clearFromClientMap(int fd);
		int HandleErr(int fd, Client *client, int ret, const std::string &reason,size_t &i);
};

#endif