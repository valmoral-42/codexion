/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   actions.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jcamarer <jcamarer@student.42urduliz.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/10 11:58:49 by jcamarer          #+#    #+#             */
/*   Updated: 2026/09/15 12:10:03 by jcamarer         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	do_compiling(t_coder *coder)
{
	print_status(coder, "is compiling");
	pthread_mutex_lock(&coder->mutex);
	coder->compile_counter += 1;
	coder->last_compile_start = get_time();
	pthread_mutex_unlock(&coder->mutex);
	ft_usleep(coder->params->time_to_compile);
}

void	do_debugging(t_coder *coder)
{
	print_status(coder, "is debugging");
	ft_usleep(coder->params->time_to_debug);
}

void	do_refactoring(t_coder *coder)
{
	print_status(coder, "is refactoring");
	ft_usleep(coder->params->time_to_refactor);
}
