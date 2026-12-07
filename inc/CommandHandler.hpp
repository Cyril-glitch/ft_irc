/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CommandHandler.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:02:59 by cycolonn          #+#    #+#             */
/*   Updated: 2026/12/07 19:03:23 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef COMMAND_HPP
#define COMMAND_HPP

#include "Client.hpp"
#include <map>

class Server;
class Channel;

struct t_msg
		{
			std::string prefix;
			std::string command;
			std::string params;
		};


class CommandHandler
{
	public:

		CommandHandler();
		CommandHandler(const CommandHandler &src);
		~CommandHandler();

		CommandHandler& operator=(const CommandHandler&rhs);

		void execute(Server& Server, Client &client, const std::string &input);
		
		typedef void (CommandHandler::*CommandFunc)(Server& server, Client& client, const t_msg& msg);
		
	private:

		t_msg _msg;
		std::map<std::string, CommandFunc> _cmds;

		t_msg parse(const std::string &input);
		
		void handlePass(Server& server, Client& client, const t_msg &msg);
		void handleNick(Server& server, Client& client, const t_msg &msg);
		void handleUser(Server& server, Client& client, const t_msg &msg);
		void handleJoin(Server& server, Client& client, const t_msg &msg);
		void handlePart(Server& server, Client& client, const t_msg &msg);
		void handlePrivmsg(Server& server, Client& client, const t_msg &msg);
		void handleKick(Server& server, Client& client, const t_msg &msg);
		void handleInvite(Server& server, Client& client, const t_msg &msg);
		void handleTopic(Server& server, Client& client, const t_msg &msg);
		void handleMode(Server& server, Client& client, const t_msg &msg);
		void handleQuit(Server& server, Client& client, const t_msg &msg);
		void handlePing(Server& server, Client& client, const t_msg &msg);
		void handleWho(Server& server, Client& client, const t_msg &msg);
		void modeKey(Client& client, Channel* channel, bool adding, const std::string &param);
		void modeLimit(Client& client, Channel* channel, bool adding, const std::string &param);
		void modeOperator(Server& server, Client& client, Channel* channel, bool adding, const std::string &param);
		void modeInvite(Client& client, Channel* channel, bool adding);
		void modeTopic(Client& client, Channel* channel, bool adding);
		
};

#endif