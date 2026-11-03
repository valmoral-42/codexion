/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jcamarer <jcamarer@student.42urduliz.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/15 12:39:58 by jcamarer          #+#    #+#             */
/*   Updated: 2026/09/15 12:47:12 by jcamarer         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	print_status(t_coder *coder, char *status)
{
	long	time;

	pthread_mutex_lock(coder->print_mutex);
	if (check_stop(coder) == 1)
	{
		pthread_mutex_unlock(coder->print_mutex);
		return ;
	}
	time = get_time() - coder->params->start_time;
	printf("%ld %d %s\n", time, coder->id, status);
	pthread_mutex_unlock(coder->print_mutex);
}
