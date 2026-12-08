/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CommandUtils.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 11:51:16 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 11:52:53 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef COMMANDUTILS_HPP
#define COMMANDUTILS_HPP

#include <string>

class Server;
class Client;
class Channel;

/*Envoie une reponse d'erreur au client : ":ircserv <code> <nick> <msg>"*/
void		sendError(Client &client, const std::string &code, const std::string &msg);

/*Renvoie le channel si il existe et que le client en est membre, sinon envoie 403 ou 442 et renvoie NULL*/
Channel*	getMemberChannel(Server &server, Client &client, const std::string &channelName);

/*Renvoie true si le client est operateur du channel, sinon envoie 482 et renvoie false*/
bool		checkOperator(Client &client, Channel *channel);

#endif