/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cycolonn <cycolonn@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 16:09:50 by cycolonn          #+#    #+#             */
/*   Updated: 2026/12/03 20:03:548 by cycolonn         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/Server.hpp"

/*-----------------------------------------------------------------------------------------------------------*/
//CANONIC FORM

Server::Server() : _port(6667) , _serverFd(-1)
{
}

Server::Server(int port, const std::string &password) : _port(port), _serverFd(-1), _password(password)
{
}

Server::Server(const Server &src)
{
	(void)src;
}

void Server::closeClientsMap()
{
	client_iterator it = _clients.begin();

	while (it != _clients.end())
	{
		close(it->first);
		delete(it->second);
		it++;
	}
	_clients.clear();
}

void Server::closeChannelsMap()
{
	channel_iterator it = _channels.begin();

	while (it != _channels.end())
	{
		delete (it->second);
		it++;
	}
	_channels.clear();
}

void Server::closeFds()
{
	if (_serverFd >= 0)
	{
		close(_serverFd);
		_serverFd = -1;
	}
	_pollFds.clear();
}

Server::~Server()
{
	closeClientsMap();
	closeChannelsMap();
	closeFds();
}

Server& Server::operator=(const Server &rhs)
{
	(void)rhs;
	return *this;
}

/*-----------------------------------------------------------------------------------------------------------*/
//INIT SERVER SOCKET

void Server::createSocket()
{
	/*
		AF_INET = IPV4
		SOCK_STREAM = Socket de type TCP
		IPPROTO_TCP = Protocole de type TCP
	*/
	_serverFd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (_serverFd < 0)
		throw(std::runtime_error("Error: failed to create socket."));
}

void Server::setSocket()
{
	int opt = 1;

	/*No time wait between server connections*/
	if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)))
		throw(std::runtime_error("Error: setsockopt failed."));

	/*Enable nonblock mode*/ 
	if (fcntl(_serverFd, F_SETFL, O_NONBLOCK))
		throw(std::runtime_error("Error: fcntl failed."));
}

void Server::bindSocket()
{
	/*Creer un struct pour recuperer l'adresse du server*/
	sockaddr_in serverAddr;

	/*On defini le type d'adresse du server*/
	std::memset(&serverAddr, 0, sizeof(serverAddr));
	serverAddr.sin_family = AF_INET;						//bind IPV4
	serverAddr.sin_addr.s_addr = INADDR_ANY;				//bind with any host IP
	serverAddr.sin_port = htons(_port);						//bind port

	/*On le lie a son socket*/
	if (bind(_serverFd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)))
		throw(std::runtime_error("Error: bind failed."));
}

void Server::addPollFds(int fd)
{
	struct pollfd pfd;
	pfd.fd = fd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollFds.push_back(pfd);
}

void Server::init()
{
	createSocket();
	setSocket();
	bindSocket();
	if (listen(_serverFd, SOMAXCONN) == -1)
		throw(std::runtime_error("Error: listen failed."));
	addPollFds(_serverFd);
}

/*-----------------------------------------------------------------------------------------------------------*/
//RUN LOOP

void Server::setPollEvents()
{
	/*active ou desactive la surveillance de l'evenement POLLOUT*/
	for (size_t i = 1; i < _pollFds.size(); ++i)
	{
		int fd = _pollFds[i].fd;
		if (_clients.count(fd) && !_clients[fd]->getReceivedFromServer().empty())
			_pollFds[i].events |= POLLOUT;
		else
			_pollFds[i].events &= ~POLLOUT;
	}
}

int Server::HandleErr(int fd, Client *client, int err, const std::string &reason,size_t &i)
{
	if (err == -1) disconnectClient(fd, client, reason);
	if (err == -1 || err == -2) i--;
	else return 0; 
	return  1;
}

void Server::run()
{
	/*active ou desactive la surveillance de l'evenement POLLOUT*/
	setPollEvents();

	/*Programmme en attente d'evenement sur son socket*/
	if (poll(&_pollFds[0], _pollFds.size(), -1) == -1) return;

	/*Gere l'arrivee d'un nouveaux client*/
	if (_pollFds[0].revents & POLLIN)
		acceptNewClient();

	/*Reception ou envoie des donnees*/
	for (size_t i = 1; i < _pollFds.size(); i++)
	{ 	
		int fd = _pollFds[i].fd;
		Client *cur_client = _clients[fd];  

		if (_pollFds[i].revents & POLLIN)
		{
			int err = receiveFromClient(fd,cur_client);
			if (HandleErr(fd,cur_client, err, "Error: recv().",i)) continue;			
		}
		if (_pollFds[i].revents & POLLOUT)
		{
			int err = sendToClient(fd, cur_client);
			if (HandleErr(fd,cur_client, err,"Error: send()", i)) continue;
		}
	}
}

/*-----------------------------------------------------------------------------------------------------------*/
//HANDLE CLIENT

void Server::acceptNewClient()
{
	/*Creer une structure pour recuperer les infos sur l'adresse du client*/
	struct sockaddr_in clientAddr;
	std::memset(&clientAddr, 0, sizeof(clientAddr));
	socklen_t addrLen = sizeof(clientAddr);

	/*Recupere l'adresse du client*/
	int clientFd = accept(_serverFd, (struct sockaddr *)&clientAddr, &addrLen);
	if (clientFd < 0) return;

	/*Set le Client en mode non bloquant*/
	fcntl(clientFd, F_SETFL, O_NONBLOCK);

	/*Ajoute le nouveaux client dans la map(fd, client)*/
	_clients[clientFd] = new Client(clientFd, inet_ntoa(clientAddr.sin_addr));

	/*creer le pollfd du nouveaux client*/
	addPollFds(clientFd);
}

int Server::receiveFromClient(int fd, Client *client)
{
	if (!isConnectedClient(fd)) return 0;

	char buf[1024];
	std::memset(&buf, 0, sizeof(buf));
	
	/*recupere la taille du message recu*/
	ssize_t bytesRead = recv(fd, buf, sizeof(buf) -1, 0);

	/*Check les deconnection ou les erreur de reseau*/
	if (bytesRead <= 0) return -1;

	/*stock les donnees recu*/
	client->buf_append(buf);

	/*On extrait et execute chaque lignes*/
	while (client->buf_complete())
	{
		std::string line = client->getNextCommand();
		_cmdHandler.execute(*this, *client , line);
		if (!isConnectedClient(fd)) return -2;
	}
	return 1;
}

int Server::sendToClient(int fd,Client *client)
{ 
	if (!isConnectedClient(fd)) return 0;

	/*recuper le buffer de sorti du client*/
	std::string out = client->getReceivedFromServer();
	
	if (out.empty()) return 0;

	/*envoie des donnees*/
	ssize_t bytesWrite = send(fd, out.c_str(), out.size(), 0);

	/*Check les deconnection ou les erreur de reseau*/
	if (bytesWrite <= 0) return -1 ;

	/*efface la partie du buffer qui a ete envoye*/
	client->clearSentBytes(bytesWrite);
	return 1;
}

/*-----------------------------------------------------------------------------------------------------------*/
//disconnectClient

void Server::unplugClient(int fd)
{
	/*retire la socket du client*/
	for (size_t i = 1; i < _pollFds.size(); ++i)
	{
		if (_pollFds[i].fd == fd)
		{
			_pollFds.erase(_pollFds.begin() + i);
			break;
		}
	}
}

void Server::clearFromClientMap(int fd)
{
	/*libere la memoire alloue au client*/
	client_iterator itc = _clients.find(fd);
	if (itc != _clients.end())
	{
		delete itc->second;
		_clients.erase(itc);
	}
}

void Server::disconnectClient(int fd, Client *client, const std::string &reason)
{ 	
	unplugClient(fd);
	removeFromChannels(fd, client, reason);
	close(fd);
	clearFromClientMap(fd);	
}

/*-----------------------------------------------------------------------------------------------------------*/
//Getters Setters

bool Server::isConnectedClient(int fd)
{ 
	client_iterator it = _clients.find(fd);
	return ((it != _clients.end()));
}

bool isSpecial(char c)
{
	return (c == '[' || c == ']' || c == '\'' || c == '`' || c == '_' || c == '^' || c == '{' || c == '|' || c == '}');
}


bool Server::isValideNickname(std::string nickName)
{	 
	if (nickName.empty() || nickName.size() > 9) return false;
	for (size_t i = 0; i < nickName.size(); i++)
	{
		if (i == 0)
			if (!(std::isalpha(nickName[i]) || isSpecial(nickName[i]))) return false; 
		if (!(std::isalnum(nickName[i]) || isSpecial(nickName[i])|| nickName[i] == '-')) return false; 
	}
	return true;
}

bool Server::isNickInUse(std::string nickName)
{
	client_iterator it = _clients.begin();
	while (it != _clients.end())
	{
		if (it->second->get_nickname() == nickName) 
			return true;
		it++;
	}
	return false;
}

std::string Server::getPassword() const
{
	return _password;
}

Client* Server::getClientByFd(int fd)
{
	client_iterator it = _clients.find(fd);
	if (it != _clients.end())
		return it->second;
	return NULL;
}

Client* Server::getClientByNickName(const std::string &nickname)
{
	client_iterator it = _clients.begin();
	if (nickname.empty())
		return NULL;
	while (it != _clients.end())
	{
		if (it->second->get_nickname() == nickname)
			return it->second;
		++it;
	}
	return NULL;
}


/*-----------------------------------------------------------------------------------------------------------*/
//HANDLE CHANNNEL

Channel* Server::getChannel(const std::string &name)
{
	channel_iterator it = _channels.begin();
	while (it != _channels.end())
	{
		if (it->second->getName() == name)
			return it->second;
		it++;
	}
	return NULL;
}

void Server::createChannel(const std::string &name, Client *creator)
{
	if (getChannel(name)) return;

	Channel* newChan = new Channel(name);
	newChan->addMember(creator->get_fd(), creator);
	newChan->addOperator(creator->get_fd(), creator);

	_channels[name]= newChan;
}

void Server::removeEmptyChan(const std::string &name)
{
	Channel* channel = getChannel(name);
	if (!channel)
		 return ;
	if (channel->isEmpty())
	{
		delete channel; 
		_channels.erase(name);
	}
}

void Server::removeFromChannels(int fd, Client *client, const std::string &reason)
{
	if (!client) return;

	channel_iterator it = _channels.begin();
    while (it != _channels.end())
    {
		it->second->removeInvited(fd); //gab 0412
        if (it->second->isMember(fd))
		{
			it->second->broadcast(":" + client->get_nickname() + " QUIT :" + reason + "\r\n", fd);
            it->second->removeMember(fd);
			it->second->removeOperator(fd);
			if(it->second->isEmpty())
			{
				delete it->second;
				_channels.erase(it++);
				continue;
			}
		}
        it++;
    }
}

void Server::broadcastToChannels(int fd, Client *client, const std::string &oldNick, const std::string &newNick)
{
	if (!client) return;

	channel_iterator it = _channels.begin();
    while (it != _channels.end())
    {
        if (it->second->isMember(fd))
			it->second->broadcast(":" + oldNick + " NICK :" + newNick + "\r\n", fd);
        it++;
    }
}