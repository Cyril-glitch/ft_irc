/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cycolonn <cycolonn@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 19:31:15 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/03 18:13:16 by cycolonn         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/Client.hpp"

Client::Client(int fd, const std::string &ip) : _fd(fd), _ip(ip), _hasPass(false), _hasNick(false), _hasUser(false)
{
}

Client::Client() : _fd(-1), _hasPass(false), _hasNick(false), _hasUser(false)
{
}

Client &Client::operator=(const Client &rhs)
{
	if (this != &rhs)
	{
		_fd = rhs._fd;
		_ip = rhs._ip;
		_nickname = rhs._nickname;
		_username = rhs._username;
		_realname = rhs._realname;
		_password = rhs._password;
		_hasPass = rhs._hasPass;
		_hasNick = rhs._hasNick;
		_hasUser = rhs._hasUser;
		_sendToServer = rhs._sendToServer;
		_receivedFromServer = rhs._receivedFromServer;
	}
	return *this;
}

Client::~Client()
{
}

Client::Client(const Client &src) : _fd(src._fd), _ip(src._ip), _nickname(src._nickname),
	_username(src._username), _realname(src._realname), _password(src._password),
	_hasPass(src._hasPass), _hasNick(src._hasNick), _hasUser(src._hasUser),
	_sendToServer(src._sendToServer), _receivedFromServer(src._receivedFromServer)
{
}

int Client::get_fd() const
{
	return _fd;
}

std::string Client::get_nickname() const
{
	return _nickname;
}

std::string Client::get_ip() const
{
	return _ip;
}

std::string Client::get_username() const
{
	return _username;
}

std::string Client::get_password() const
{
	return _password;
}


void Client::set_nickname(const std::string &nickname) 
{
	_nickname = nickname;
	_hasNick = true;
}

void Client::set_password(const std::string &password) 
{
	_password = password;
}

void Client::set_username(const std::string &username) 
{
	_username = username;
	_hasUser = true;
}

void Client::set_realname(const std::string &realname) 
{
	_realname = realname;
}

void Client::setPassValid(bool valid)
{
    _hasPass = valid;
}

bool Client::isRegistered() const
{
	return _hasPass && _hasNick && _hasUser;
}

void Client::buf_append(const std::string &data)
{
	_sendToServer += data;
}

bool Client::buf_complete(void) const
{
	//return _input_buf.find("\r\n") != std::string::npos;
	return _sendToServer.find('\n') != std::string::npos;
}

std::string Client::getNextCommand()
{
	//size_t pos = _input_buf.find("\r\n");
	size_t pos = _sendToServer.find_first_of('\n');
	std::string cmd = _sendToServer.substr(0, pos);
	//_input_buf.erase(0, pos + 2);
	_sendToServer.erase(0, pos + 1);
	if (!cmd.empty() && cmd[cmd.size() - 1] == '\r')
        cmd.erase(cmd.size() - 1);
	return cmd;	
}

void  Client::addToReceptionBuffer(const std::string &msg)
{
	_receivedFromServer += msg;
}

std::string &Client::getReceivedFromServer()
{
	return _receivedFromServer;
}

void Client::clearSentBytes(size_t n)
{
	_receivedFromServer.erase(0, n);
}